##ifdef SDL3GPU
#version 450
##endif
##ifdef GL_ES
#version 300 es
precision mediump float;
precision mediump int;
precision lowp usampler2D;
##endif
##ifdef GL_CORE
#version 140
#extension GL_ARB_explicit_attrib_location:require
##endif

#define MAX_LIGHTS                      48 /* Must match up with BRender */
#define MAX_CLIP_PLANES                 6
#define SPECULARPOW_CUTOFF              0.6172
#define BR_SCALAR_EPSILON               1.192092896e-7f

#define ENABLE_PSX_SIMULATION           0

struct br_light
{
    vec4 position;    /* (X, Y, Z, 1) */
    vec4 direction;   /* (X, Y, Z, V), normalised. V is 1 for a light that belongs to the view */
    vec4 colour;      /* (R, G, B, 0), normalised */
    vec4 iclq;        /* (intensity, constant, linear, attenutation) */
    vec2 spot_angles; /* cosines of (inner, outer), if (0.0, 0.0), then this is a point light. */
};

##ifdef SDL3GPU
layout(std140, set = 1, binding = 1) uniform br_scene_state
##else
layout(std140) uniform br_scene_state
##endif
{
    vec4 eye_view; /* Eye position in view-space */

    /* SDL3 GPU clips each uniform slot at 4096 bytes. The block just fits. */
    vec4 clip_planes[MAX_CLIP_PLANES];
    uint num_clip_planes;

    float yon_z;
    uint num_lights;

    br_light lights[MAX_LIGHTS];
};

##ifdef SDL3GPU
layout(std140, set = 1, binding = 0) uniform br_model_state
##else
layout(std140) uniform br_model_state
##endif
{
    mat4 model_view;
    mat4 projection;
    mat4 projection_brender;
    mat4 mvp;
    mat4 normal_matrix;
    mat4 environment;
    mat4 map_transform;
    vec4 surface_colour;
    vec4 clear_colour;
    vec4 eye_m; /* Eye position in model-space */

    float ka; /* Ambient mod */
    float ks; /* Specular mod (doesn't seem to be used by Croc) */
    float kd; /* Diffuse mod */
    float power;
    uint lighting; /* Is this surface lit? */
    int uv_source;
    bool disable_colour_key;
    bool disable_texture;
    bool fog_enabled;
    float depth_bias; /* Clip-space z offset per unit of w (BrSetScreenZOffset) */
    vec4 fog_colour;
    float fog_min;
    float fog_max;
    float alpha;
    uint prelit;
    uint two_sided; /* 0: no, 1: yes, 2: yes, and the view is mirrored */
    uint force_front; /* Is this surface in front of everything? */
};

##ifdef SDL3GPU
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec3 aNormal;
layout(location = 3) in vec4 aColour;
##else
in vec3 aPosition;
in vec2 aUV;
in vec3 aNormal;
in vec4 aColour;
##endif

##ifdef SDL3GPU
layout(location = 0) out vec4 position;
layout(location = 1) out vec2 uv;
layout(location = 2) out vec4 normal;
layout(location = 3) out vec4 colour;
##else
out vec4 position;
out vec4 normal;
out vec2 uv;
out vec4 colour;
##endif

##ifdef SDL3GPU
layout(location = 4) out vec3 rawPosition;
layout(location = 5) out vec3 rawNormal;
##else
out vec3 rawPosition;
out vec3 rawNormal;
##endif

##ifdef SDL3GPU
layout(location = 6) out vec3 v_frag_pos;
layout(location = 7) out float v_view_z;
layout(location = 8) out vec3 back_colour;
##else
out vec3 v_frag_pos;
out float v_view_z;
out vec3 back_colour;
##endif

/* Like BrVector3Normalise */
vec3 normaliseVector(in vec3 v)
{
    float len2 = dot(v, v);

    return len2 > 0.0 ? v * inversesqrt(len2) : vec3(1.0, 0.0, 0.0);
}

float specularPower(in float _dot)
{
    return _dot * ks / (power - power * _dot + _dot);
}

/*
 * What one light adds to the colour of a vertex. This is the light of the
 * original (softrend/light24.c): it is worked out in the space of the model,
 * and a direct light sees the eye from the origin of the model.
 */
vec3 lightingColour(in br_light alp, in vec3 n, in vec3 base)
{
    bool view_light = alp.direction.w != 0.0;
    vec3 eye = view_light ? vec3(0.0, 0.0, 1.0) : normaliseVector(eye_m.xyz);
    vec3 direction = alp.direction.xyz;
    vec3 colour;
    float _dot;

    if (view_light)
        n = normaliseVector(mat3(normal_matrix) * n);
    else
        direction = normaliseVector(direction * mat3(model_view));

    if (alp.position.w == 0.0) {
        float intensity = alp.iclq.x;

        _dot = dot(direction, n) * intensity;
        if (_dot <= 0.0)
            return vec3(0.0);
        colour = base * (_dot * kd);
        if (ks != 0.0) {
            _dot = dot(normaliseVector(direction + eye), n);
            if (_dot > SPECULARPOW_CUTOFF)
                colour += intensity * specularPower(_dot);
        }
        return colour * alp.colour.rgb;
    }

    /* Vector between the point and the light source */
    vec3 dirn = alp.position.xyz - position.xyz;
    if (!view_light)
        dirn = dirn * mat3(normal_matrix);

    float dist = length(dirn);
    if (dist <= BR_SCALAR_EPSILON)
        return vec3(0.0);
    dirn /= dist;

    float attn = 1.0 / (alp.iclq.y + alp.iclq.z * dist + alp.iclq.w * dist * dist);
    if (alp.spot_angles != vec2(0.0)) {
        float dot_spot = dot(dirn, direction);

        if (dot_spot < alp.spot_angles.y)
            return vec3(0.0);
        if (dot_spot < alp.spot_angles.x)
            attn *= (alp.spot_angles.y - dot_spot) / (alp.spot_angles.y - alp.spot_angles.x);
    }

    _dot = dot(dirn, n);
    if (_dot <= 0.0)
        return vec3(0.0);
    colour = base * (_dot * kd);
    if (ks != 0.0) {
        _dot = dot(2.0 * _dot * n - dirn, eye);
        if (_dot > SPECULARPOW_CUTOFF)
            colour += specularPower(_dot);
    }
    return colour * attn * alp.colour.rgb;
}

vec3 surfaceColourLit(in vec3 n)
{
    vec3 base = surface_colour.rgb;
    vec3 lit = base * ka;

    /* C2 shadows disable the lights and darken the ground with ka. */
    for (uint i = 0u; i < num_lights; ++i)
        lit += lightingColour(lights[i], n, base);
    return clamp(lit, 0.0, 1.0);
}

#if ENABLE_PSX_SIMULATION
vec4 PSXify_pos(in vec4 vertex, in vec2 resolution)
{
    vec4 snappedPos = vertex;
    snappedPos.xyz = vertex.xyz / vertex.w;
    snappedPos.xy = floor(resolution.xy * snappedPos.xy) / resolution;
    snappedPos.xyz *= vertex.w;
    return snappedPos;
}
#endif

void main()
{
    v_frag_pos = vec3((projection_brender * model_view) * vec4(aPosition, 1.0));
    vec4 pos = vec4(aPosition, 1.0);

    position = model_view * pos;
    v_view_z = position.z;
    /* port: some C2 models (road, sky) have zero normals; normalize(0) is NaN */
    vec3 nrm = mat3(normal_matrix) * aNormal;
    normal = vec4(dot(nrm, nrm) > 1e-12 ? normalize(nrm) : vec3(0.0), 0);
    uv = aUV;

    /* The back of a two-sided surface is lit with the reversed normal. */
    if (prelit == 1u) {
        colour = vec4(aColour.rgb, 1);
        back_colour = colour.rgb;
    } else if (lighting == 1u) {
        colour = vec4(surfaceColourLit(aNormal), 1.0);
        back_colour = two_sided != 0u ? surfaceColourLit(-aNormal) : colour.rgb;
    } else {
        colour = vec4(surface_colour.rgb, 1.0);
        back_colour = colour.rgb;
    }

    rawPosition = aPosition;
    rawNormal   = aNormal;

#if ENABLE_PSX_SIMULATION
    pos = PSXify_pos(mvp * pos, vec2(200.0, 150.0));
#else
    pos = projection * model_view * pos;
#endif

##ifdef SDL3GPU
    // In some window sizes the edge of a flat element hits the centre of pixels
    // exactly. Whether they belong to it depends on the graphics card, and they
    // would show the first row of the texture again. Move it a hundredth of a
    // pixel to the top left (y runs down here).
    if (pos.w == 1.0)
        pos.xy -= vec2(3e-5);

    pos.z += depth_bias * pos.w;

    // SDL3 GPU NDC has Z in [0, 1] (near=0) like D3D/Vulkan, but BRender's
    // projection is GL-style (NDC z [-1,1]). Replicate the GL depthRange remap:
    pos.z = (pos.z + pos.w) * 0.5;
    if (force_front != 0u)
        pos.z = 0.0;
##else
    if (force_front != 0u)
        pos.z = -pos.w;
##endif

    gl_Position = pos;
}
