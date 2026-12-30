/*
 * Real BRender primitive library for the SDL3 platform ("Default-Primitives-Float").
 *
 * softrend (the same software renderer the retail DOS build used) transforms,
 * clips and lights geometry, then hands screen-space triangles to this library
 * through br_primitive_state_renderBegin/renderEnd. This module rasterizes
 * them into the SDLREND memory pixelmaps:
 *
 *   - textured triangles (RGBA_4444 / RGB_565 colour maps, nearest sampling,
 *     wrapping repeats)
 *   - per-pixel 16-bit depth buffering (test + write)
 *   - magenta chroma key plus texel-alpha transparency
 *   - constant/vertex colour modulation and opacity blending
 *
 * Interface patterns follow drivers/d3d/{pstate,match,plib,sbuffer}.c, which
 * target the same core in the retail hardware path.
 */

#include <brender/brender.h>
#include "core/fw/devlist.h"
#include "core/fw/object.h"
#include "core/fw/objectc.h"
#include "core/fw/resource.h"
#include "core/fw/tokenval.h"

#include "c2_string.h"
#include <math.h>
#include <string.h>

#include <SDL3/SDL_stdinc.h>


#define SDL_PRIM_UNSUPPORTED 0x1002

/* Driver-private primitive flags (values follow drivers/d3d/types.h) */
#define PRIMF_SMOOTH            0x001
#define PRIMF_PERSPECTIVE       0x002
#define PRIMF_DECAL             0x004
#define PRIMF_DEPTH_WRITE       0x010
#define PRIMF_COLOUR_WRITE      0x020
#define PRIMF_BLEND             0x080
#define PRIMF_MODULATE          0x200
#define PRIMF_TEXTURE_BUFFER    0x400
#define PRIMF_DEPTH_BUFFER      0x800
#define PRIMF_SHADE_TABLE       0x1000

/* Public block flags (drivers/softrend/types.h) */
#define BR_PRIMF_BLENDED        0x00000008

static br_uint_32 sdlplib_timestamp;

#define SDLPLIB_TIMESTAMP() (sdlplib_timestamp += 2)

/* Component masks (1 << brp_components) */
#define CM_SX   (1u << 5)
#define CM_SY   (1u << 6)
#define CM_SZ   (1u << 7)
#define CM_U    (1u << 8)
#define CM_V    (1u << 9)
#define CM_W    (1u << 4)
#define CM_A    (1u << 10)
/* Index and alpha share component 10 in BRender's vertex layout. */
#define CM_I    (1u << 10)
#define CM_R    (1u << 11)
#define CM_G    (1u << 12)
#define CM_B    (1u << 13)

typedef struct br_buffer_stored_sdl {
    br_buffer_stored_dispatch* dispatch;

    char* identifier;
    br_device* device;
    void* plib;

    br_device_pixelmap* pm;
    int blended;   /* format carries alpha */
} br_buffer_stored_sdl;

typedef struct br_primitive_state_sdl {
    br_primitive_state_dispatch* dispatch;

    char* identifier;
    br_device* device;
    void* plib;

    struct {
        br_uint_32 flags;
        br_buffer_stored* colour_map;
        br_buffer_stored* index_shade;
        br_buffer_stored* index_blend;
        br_token colour_type;
        br_float alpha_val;
        br_token map_interpolation;
        br_token map_width_limit;
        br_token map_height_limit;
        br_token fog_type;
        br_colour fog_colour;
        br_float fog_min;
        br_float fog_max;
        br_uint_32 timestamp;
        br_uint_32 timestamp_major;
    } prim;

    struct {
        br_device_pixelmap* pixelmap;
        br_device_pixelmap* depth;
        br_uint_32 timestamp;
        br_uint_32 timestamp_major;
    } out;

    struct {
        br_token type;
        br_token space;
        br_uint_32 timestamp;
    } cull;
    struct {
        br_colour colour;
        br_scalar opacity;
        br_scalar ka;
        br_scalar kd;
        br_scalar ks;
        br_scalar power;
        br_boolean lighting;
        br_boolean prelighting;
        br_boolean force_front;
        br_boolean force_back;
        br_scalar depth_bias;
        br_token colour_source;
        br_token opacity_source;
        br_token mapping_source;
        br_matrix23 map_transform;
        br_uint_32 timestamp;
        br_uint_32 timestamp_transform;
    } surface;
    struct {
        void* last_block;
        br_token last_type;
        br_uint_32 timestamp_prim;
        br_uint_32 timestamp_out;
        /* Material map_transform (2x3 matrix: scale/translate UVs) */
        float map_transform[3][2];
    } cache;
} br_primitive_state_sdl;

typedef struct br_primitive_library_sdl {
    br_primitive_library_dispatch* dispatch;

    char* identifier;
    br_device* device;
    void* object_list;
} br_primitive_library_sdl;

/* ============================ timestamps ============================ */

static br_uint_32 C2_HOOK_CDECL Timestamp(void) {
    return SDLPLIB_TIMESTAMP();
}

/* ========================= buffer stored object ========================= */

static void C2_HOOK_CDECL buffer_free(br_buffer_stored_sdl* self) {
    ((br_primitive_library_sdl*)self->plib)->dispatch->_remove((br_object_container*)self->plib, (br_object*)self);
    BrResFreeNoCallback(self);
}

static char* C2_HOOK_CDECL buffer_identifier(br_buffer_stored_sdl* self) {
    return self->identifier;
}

static br_token C2_HOOK_CDECL buffer_type(br_buffer_stored_sdl* self) {
    (void)self;
    return BRT_BUFFER_STORED;
}

static br_boolean C2_HOOK_CDECL buffer_isType(br_buffer_stored_sdl* self, br_token t) {
    (void)self;
    return t == BRT_BUFFER_STORED || t == BRT_OBJECT;
}

static br_device* C2_HOOK_CDECL buffer_device(br_buffer_stored_sdl* self) {
    return self->device;
}

static br_int_32 C2_HOOK_CDECL buffer_space(br_buffer_stored_sdl* self) {
    (void)self;
    return sizeof(br_buffer_stored_sdl);
}

static br_tv_template_entry bufferNullTemplateEntries[1];

static br_tv_template bufferNullTemplate = {
    BR_ASIZE(bufferNullTemplateEntries),
    bufferNullTemplateEntries,
};

static br_tv_template* C2_HOOK_CDECL buffer_templateQuery(br_buffer_stored_sdl* self) {
    (void)self;
    return &bufferNullTemplate;
}

static br_error C2_HOOK_CDECL buffer_query(br_buffer_stored_sdl* self, br_uint_32* pvalue, br_token t) {
    (void)self; (void)t;
    if (pvalue != NULL) {
        *pvalue = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL buffer_queryBuffer(br_buffer_stored_sdl* self, br_uint_32* pvalue, void* extra, br_size_t extra_size, br_token t) {
    (void)self; (void)pvalue; (void)extra; (void)extra_size; (void)t;
    return 0;
}

static br_error C2_HOOK_CDECL buffer_queryMany(br_buffer_stored_sdl* self, br_token_value* tv, void* extra, br_size_t extra_size, br_int_32* pcount) {
    (void)self; (void)tv; (void)extra; (void)extra_size;
    if (pcount != NULL) {
        *pcount = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL buffer_queryManySize(br_buffer_stored_sdl* self, br_size_t* psize, br_token_value* tv) {
    (void)self; (void)psize; (void)tv;
    if (psize != NULL) {
        *psize = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL buffer_queryAll(br_buffer_stored_sdl* self, br_token_value* buffer, br_size_t buffer_size) {
    (void)self; (void)buffer; (void)buffer_size;
    return 0;
}

static br_error C2_HOOK_CDECL buffer_queryAllSize(br_buffer_stored_sdl* self, br_size_t* psize) {
    (void)self;
    if (psize != NULL) {
        *psize = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL buffer_update(br_buffer_stored_sdl* self, br_device_pixelmap* pm, br_token_value* tv) {
    (void)tv;
    self->pm = pm;
    return 0;
}

static br_buffer_stored_dispatch bufferSDLDipatch = {
    NULL,
    NULL,
    NULL,
    NULL,
    (void*)buffer_free,
    (void*)buffer_identifier,
    (void*)buffer_type,
    (void*)buffer_isType,
    (void*)buffer_device,
    (void*)buffer_space,
    (void*)buffer_templateQuery,
    (void*)buffer_query,
    (void*)buffer_queryBuffer,
    (void*)buffer_queryMany,
    (void*)buffer_queryManySize,
    (void*)buffer_queryAll,
    (void*)buffer_queryAllSize,
    (void*)buffer_update,
};

static br_error BufferStoredSDLAllocate(br_primitive_library_sdl* plib, br_buffer_stored** psm, br_token use, br_device_pixelmap* pm, br_token_value* tv) {
    br_buffer_stored_sdl* sm;
    const char* ident;

    (void)tv;
    switch (use) {
    case BRT_TEXTURE_O:
    case BRT_COLOUR_MAP_O:
        ident = "Texture";
        break;
    case BRT_INDEX_SHADE_O:
        ident = "Shade-Table";
        break;
    case BRT_INDEX_BLEND_O:
        ident = "Blend-Table";
        break;
    case BRT_UNKNOWN:
        /* BrTableUpdate() allocates table buffers through BRT_UNKNOWN. */
        ident = "Table";
        break;
    default:
        return SDL_PRIM_UNSUPPORTED;
    }

    if (pm == NULL) {
        return SDL_PRIM_UNSUPPORTED;
    }

    sm = BrResAllocate(plib, sizeof(*sm), BR_MEMORY_OBJECT);
    if (sm == NULL) {
        return SDL_PRIM_UNSUPPORTED;
    }
    sm->dispatch = &bufferSDLDipatch;
    sm->identifier = BrResStrDup(sm, ident);
    sm->device = plib->device;
    sm->plib = plib;
    sm->pm = pm;
    sm->blended = (pm->pm_type == (br_uint_8)BR_PMT_RGBA_4444 || pm->pm_type == (br_uint_8)BR_PMT_ARGB_1555);

    plib->dispatch->_addFront((br_object_container*)plib, (br_object*)sm);

    *psm = (br_buffer_stored*)sm;
    return 0;
}

/* ============================ primitive state ============================ */

/* 64-bit-safe object converter: conv=3 truncates pointers to 32 bits
 * (retail x86 behaviour), so pointer entries use a custom converter. */
static br_error C2_HOOK_CDECL ptr_custom_query(br_uint_32* pvalue, void** extra, br_size_t* extra_size, void* block, br_tv_template_entry* tep) {
    (void)extra; (void)extra_size;
    *(void**)pvalue = *(void**)((char*)block + tep->offset);
    return 0;
}

static br_error C2_HOOK_CDECL ptr_custom_set(void* block, br_uint_32* pvalue, br_tv_template_entry* tep) {
    *(void**)((char*)block + tep->offset) = *(void**)pvalue;
    *pvalue = 1;
    return 0;
}

static br_tv_custom ptr_custom = { ptr_custom_query, ptr_custom_set, NULL };

static br_tv_template_entry primitiveSdlTemplateEntries[] = {
    { BRT_SMOOTH_B,             0, offsetof(br_primitive_state_sdl, prim.flags),              0x7, 0x1f, PRIMF_SMOOTH,       1, },
    { BRT_PERSPECTIVE_B,        0, offsetof(br_primitive_state_sdl, prim.flags),              0x7, 0x1f, PRIMF_PERSPECTIVE,  1, },
    { BRT_DECAL_B,              0, offsetof(br_primitive_state_sdl, prim.flags),              0x7, 0x1f, PRIMF_DECAL,        1, },
    { BRT_DEPTH_WRITE_B,        0, offsetof(br_primitive_state_sdl, prim.flags),              0x7, 0x1f, PRIMF_DEPTH_WRITE,  1, },
    { BRT_COLOUR_WRITE_B,       0, offsetof(br_primitive_state_sdl, prim.flags),              0x7, 0x1f, PRIMF_COLOUR_WRITE, 1, },
    { BRT_BLEND_B,              0, offsetof(br_primitive_state_sdl, prim.flags),              0x7, 0x1f, PRIMF_BLEND,        1, },
    { BRT_MODULATE_B,           0, offsetof(br_primitive_state_sdl, prim.flags),              0x7, 0x1f, PRIMF_MODULATE,     1, },
    { BRT_COLOUR_T,             0, offsetof(br_primitive_state_sdl, prim.colour_type),        0x7, 0x3,  0,                  1, },
    { BRT_COLOUR_B,             0, offsetof(br_primitive_state_sdl, prim.colour_type),        0x7, 0x1e, BRT_DEFAULT,        1, },
    { BRT_COLOUR_MAP_O,         0, offsetof(br_primitive_state_sdl, prim.colour_map),         0x7, 0x2, (uintptr_t)&ptr_custom, },
    { BRT_TEXTURE_O,            0, offsetof(br_primitive_state_sdl, prim.colour_map),         0x7, 0x2, (uintptr_t)&ptr_custom, },
    { BRT_INDEX_SHADE_O,        0, offsetof(br_primitive_state_sdl, prim.index_shade),        0x7, 0x2, (uintptr_t)&ptr_custom, },
    { BRT_INDEX_BLEND_O,        0, offsetof(br_primitive_state_sdl, prim.index_blend),        0x7, 0x2, (uintptr_t)&ptr_custom, },
    { BRT_OPACITY_X,            0, offsetof(br_primitive_state_sdl, prim.alpha_val),          0x7, 0xe,  },
    { BRT_OPACITY_F,            0, offsetof(br_primitive_state_sdl, prim.alpha_val),          0x7, 0x3,  },
    { BRT_MAP_INTERPOLATION_T,  0, offsetof(br_primitive_state_sdl, prim.map_interpolation),  0x7, 0x3,  },
    { BRT_MAP_WIDTH_LIMIT_T,    0, offsetof(br_primitive_state_sdl, prim.map_width_limit),    0x7, 0x3,  },
    { BRT_MAP_HEIGHT_LIMIT_T,   0, offsetof(br_primitive_state_sdl, prim.map_height_limit),   0x7, 0x3,  },
    { BRT_FOG_T,                0, offsetof(br_primitive_state_sdl, prim.fog_type),           0x7, 0x3,  },
    { BRT_FOG_RGB,              0, offsetof(br_primitive_state_sdl, prim.fog_colour),         0x7, 0x3,  },
    { BRT_FOG_MIN_F,            0, offsetof(br_primitive_state_sdl, prim.fog_min),            0x7, 0x3,  },
    { BRT_FOG_MAX_F,            0, offsetof(br_primitive_state_sdl, prim.fog_max),            0x7, 0x3,  },
};

static br_tv_template_entry cullSdlTemplateEntries[] = {
    { BRT_TYPE_T,   0, offsetof(br_primitive_state_sdl, cull.type),   0x7, 0x3,  },
    { BRT_SPACE_T,  0, offsetof(br_primitive_state_sdl, cull.space),  0x7, 0x3,  },
};

static br_tv_template cullSdlTemplate = {
    BR_ASIZE(cullSdlTemplateEntries),
    cullSdlTemplateEntries,
};

static br_tv_template primitiveSdlTemplate = {
    BR_ASIZE(primitiveSdlTemplateEntries),
    primitiveSdlTemplateEntries,
};

static br_tv_template_entry outputSdlTemplateEntries[] = {
    { BRT_COLOUR_BUFFER_O, 0, offsetof(br_primitive_state_sdl, out.pixelmap), 0x7, 0x2, (uintptr_t)&ptr_custom, },
    { BRT_DEPTH_BUFFER_O,  0, offsetof(br_primitive_state_sdl, out.depth),    0x7, 0x2, (uintptr_t)&ptr_custom, },
};

static br_tv_template outputSdlTemplate = {
    BR_ASIZE(outputSdlTemplateEntries),
    outputSdlTemplateEntries,
};

static br_tv_template* C2_HOOK_CDECL state_findTemplate(br_token part) {
    switch (part) {
    case BRT_PRIMITIVE:
        return &primitiveSdlTemplate;
    case BRT_OUTPUT:
        return &outputSdlTemplate;
    case BRT_CULL:
        return &cullSdlTemplate;
    default:
        break;
    }
    return NULL;
}

static void C2_HOOK_CDECL state_free(br_primitive_state_sdl* self) {
    BrResFreeNoCallback(self);
}

static char* C2_HOOK_CDECL state_identifier(br_primitive_state_sdl* self) {
    (void)self;
    return "SDL Primitive State";
}

static br_token C2_HOOK_CDECL state_type(br_primitive_state_sdl* self) {
    (void)self;
    return BRT_PRIMITIVE_STATE;
}

static br_boolean C2_HOOK_CDECL state_isType(br_primitive_state_sdl* self, br_token t) {
    (void)self;
    return t == BRT_PRIMITIVE_STATE || t == BRT_OBJECT;
}

static br_device* C2_HOOK_CDECL state_device(br_primitive_state_sdl* self) {
    return self->device;
}

static br_int_32 C2_HOOK_CDECL state_space(br_primitive_state_sdl* self) {
    (void)self;
    return sizeof(br_primitive_state_sdl);
}

static br_tv_template* C2_HOOK_CDECL state_templateQuery(br_primitive_state_sdl* self) {
    (void)self;
    return &primitiveSdlTemplate;
}

static br_error C2_HOOK_CDECL state_query(br_primitive_state_sdl* self, br_uint_32* pvalue, br_token t) {
    (void)self; (void)t;
    if (pvalue != NULL) {
        *pvalue = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL state_queryBuffer(br_primitive_state_sdl* self, br_uint_32* pvalue, void* extra, br_size_t extra_size, br_token t) {
    (void)self; (void)pvalue; (void)extra; (void)extra_size; (void)t;
    return 0;
}

static br_error C2_HOOK_CDECL state_queryMany(br_primitive_state_sdl* self, br_token_value* tv, void* extra, br_size_t extra_size, br_int_32* pcount) {
    (void)self; (void)tv; (void)extra; (void)extra_size;
    if (pcount != NULL) {
        *pcount = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL state_queryManySize(br_primitive_state_sdl* self, br_size_t* psize, br_token_value* tv) {
    (void)self; (void)psize; (void)tv;
    if (psize != NULL) {
        *psize = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL state_queryAll(br_primitive_state_sdl* self, br_token_value* buffer, br_size_t buffer_size) {
    (void)self; (void)buffer; (void)buffer_size;
    return 0;
}

static br_error C2_HOOK_CDECL state_queryAllSize(br_primitive_state_sdl* self, br_size_t* psize) {
    (void)self;
    if (psize != NULL) {
        *psize = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL state_partSet(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_token t, uintptr_t value) {
    br_error r;
    br_tv_template* tp = state_findTemplate(part);
    br_uint_32 m;

    if (tp == NULL) {
        return 0xa001;
    }
    m = 0;
    r = BrTokenValueSet(self, &m, t, value, tp);
    if (r != 0) {
        return r;
    }
    switch (part) {
    case BR_STATE_SURFACE:
        /* Update cached surface state (including map_transform) */
        self->cache.map_transform[0][0] = self->surface.map_transform.m[0][0];
        self->cache.map_transform[0][1] = self->surface.map_transform.m[0][1];
        self->cache.map_transform[1][0] = self->surface.map_transform.m[1][0];
        self->cache.map_transform[1][1] = self->surface.map_transform.m[1][1];
        self->cache.map_transform[2][0] = self->surface.map_transform.m[2][0];
        self->cache.map_transform[2][1] = self->surface.map_transform.m[2][1];
        self->surface.timestamp = Timestamp();
        break;
    case BRT_PRIMITIVE:
        self->prim.timestamp = Timestamp();
        if (m != 0) {
            self->prim.timestamp_major = Timestamp();
        }
        break;
    case BRT_OUTPUT:
        self->out.timestamp = Timestamp();
        if (m != 0) {
            self->out.timestamp_major = Timestamp();
        }
        break;
    case BRT_CULL:
        self->cull.timestamp = Timestamp();
        break;
    default:
        break;
    }
    return 0;
}

static br_error C2_HOOK_CDECL state_partSetMany(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_token_value* tv, br_int_32* pcount) {
    br_error r;
    br_tv_template* tp = state_findTemplate(part);
    br_uint_32 m;
    br_int_32 c;

    if (tp == NULL) {
        return 0xa001;
    }
    m = 0;
    r = BrTokenValueSetMany(self, &c, &m, tv, tp);
    if (r != 0 || c == 0) {
        return r;
    }
    if (pcount != NULL) {
        *pcount = c;
    }
    switch (part) {
    case BR_STATE_SURFACE:
        /* Update cached surface state (including map_transform) */
        self->cache.map_transform[0][0] = self->surface.map_transform.m[0][0];
        self->cache.map_transform[0][1] = self->surface.map_transform.m[0][1];
        self->cache.map_transform[1][0] = self->surface.map_transform.m[1][0];
        self->cache.map_transform[1][1] = self->surface.map_transform.m[1][1];
        self->cache.map_transform[2][0] = self->surface.map_transform.m[2][0];
        self->cache.map_transform[2][1] = self->surface.map_transform.m[2][1];
        self->surface.timestamp = Timestamp();
        break;
    case BRT_PRIMITIVE:
        self->prim.timestamp = Timestamp();
        if (m != 0) {
            self->prim.timestamp_major = Timestamp();
        }
        break;
    case BRT_OUTPUT:
        self->out.timestamp = Timestamp();
        if (m != 0) {
            self->out.timestamp_major = Timestamp();
        }
        break;
    case BRT_CULL:
        self->cull.timestamp = Timestamp();
        break;
    default:
        break;
    }
    return 0;
}

static br_error C2_HOOK_CDECL state_partQuery(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_uint_32* pvalue, br_token t) {
    br_tv_template* tp = state_findTemplate(part);

    (void)index;
    if (tp == NULL) {
        return 0xa001;
    }
    return BrTokenValueQuery(pvalue, NULL, 0, t, self, tp);
}

static br_error C2_HOOK_CDECL state_partQueryBuffer(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_uint_32* pvalue, br_uint_32* extra, br_size_t extra_size, br_token t) {
    br_tv_template* tp = state_findTemplate(part);

    (void)index;
    if (tp == NULL) {
        return 0xa001;
    }
    return BrTokenValueQuery(pvalue, extra, extra_size, t, self, tp);
}

static br_error C2_HOOK_CDECL state_partQueryMany(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_token_value* tv, void* extra, br_size_t extra_size, br_int_32* pcount) {
    br_tv_template* tp = state_findTemplate(part);

    (void)index; (void)extra; (void)extra_size;
    if (tp == NULL) {
        return 0xa001;
    }
    return BrTokenValueQueryMany(tv, extra, extra_size, pcount, self, tp);
}

static br_error C2_HOOK_CDECL state_partQueryManySize(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_size_t* psize, br_token_value* tv) {
    br_tv_template* tp = state_findTemplate(part);

    (void)index;
    if (tp == NULL) {
        return 0xa001;
    }
    return BrTokenValueQueryManySize(psize, tv, self, tp);
}

static br_error C2_HOOK_CDECL state_partQueryAll(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_token_value* buffer, br_size_t buffer_size) {
    br_tv_template* tp = state_findTemplate(part);

    (void)index;
    if (tp == NULL) {
        return 0xa001;
    }
    return BrTokenValueQueryAll(buffer, buffer_size, self, tp);
}

static br_error C2_HOOK_CDECL state_partQueryAllSize(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_size_t* psize) {
    br_tv_template* tp = state_findTemplate(part);

    (void)index;
    if (tp == NULL) {
        return 0xa001;
    }
    return BrTokenValueQueryAllSize(psize, self, tp);
}

static br_error C2_HOOK_CDECL state_partIndexQuery(br_primitive_state_sdl* self, br_token part, br_int_32* pindex) {
    (void)self; (void)part;
    if (pindex != NULL) {
        *pindex = -1;
    }
    return 0;
}

static br_error C2_HOOK_CDECL state_stateDefault(br_primitive_state_sdl* self, br_uint_32 mask) {
    (void)mask;
    self->prim.flags = 0;
    self->prim.colour_map = NULL;
    self->prim.index_shade = NULL;
    self->prim.index_blend = NULL;
    self->prim.alpha_val = 1.f;
    self->prim.fog_type = BRT_NONE;
    self->prim.colour_type = BRT_DEFAULT;
    self->prim.map_interpolation = BRT_NONE;
    self->prim.map_width_limit = BRT_WRAP;
    self->prim.map_height_limit = BRT_WRAP;
    self->cull.type = BRT_NONE;
    self->cull.space = BRT_MODEL;
    return 0;
}

static br_error C2_HOOK_CDECL state_stateCopy(br_primitive_state_sdl* self, br_primitive_state* source, br_uint_32 mask) {
    br_primitive_state_sdl* src = (br_primitive_state_sdl*)source;

    /* BR_STATE_PRIMITIVE (0x80000000): without copying the primitive part,
     * stored/restore loses colour_map, blend flags and opacity, so every
     * material renders with whatever live state happened to be set last */
    if ((mask & 0x80000000u) && src != NULL) {
        self->prim.flags = src->prim.flags;
        self->prim.colour_map = src->prim.colour_map;
        self->prim.index_shade = src->prim.index_shade;
        self->prim.index_blend = src->prim.index_blend;
        self->prim.colour_type = src->prim.colour_type;
        self->prim.alpha_val = src->prim.alpha_val;
        self->prim.fog_type = src->prim.fog_type;
        self->prim.fog_colour = src->prim.fog_colour;
        self->prim.fog_min = src->prim.fog_min;
        self->prim.fog_max = src->prim.fog_max;
        self->prim.map_interpolation = src->prim.map_interpolation;
        self->prim.map_width_limit = src->prim.map_width_limit;
        self->prim.map_height_limit = src->prim.map_height_limit;
    }
    if ((mask & 0x00000040u) && src != NULL) {
        self->cull.type = src->cull.type;
        self->cull.space = src->cull.space;
    }
    return 0;
}

/* =========================== triangle rasterizer =========================== */

typedef struct local_block_sdl {
    brp_block p;
    br_primitive_state_sdl* state;
    br_uint_32 sig;
} local_block_sdl;

/* Resolve a palette index for INDEX_8 textures (0 if the palette format is
 * unsupported). Palette bytes are stored blue, green, red like BRender. */
static int sdlPaletteLookup(br_pixelmap* pal, unsigned idx, unsigned* r, unsigned* g, unsigned* b) {
    if (pal == NULL || pal->pixels == NULL) {
        return 0;
    }
    if (idx >= (unsigned)pal->height) {
        return 0;
    }
    switch (pal->type) {
    case BR_PMT_RGB_565: {
        br_uint_16 c = ((br_uint_16*)pal->pixels)[idx];
        *r = (((c >> 11) & 0x1F) * 255) / 31;
        *g = (((c >> 5) & 0x3F) * 255) / 63;
        *b = ((c & 0x1F) * 255) / 31;
        return 1;
    }
    case BR_PMT_RGB_888: {
        br_uint_8* p = (br_uint_8*)pal->pixels + idx * 3;
        *b = p[0];
        *g = p[1];
        *r = p[2];
        return 1;
    }
    case BR_PMT_RGBX_888:
    case BR_PMT_RGBA_8888: {
        br_uint_8* p = (br_uint_8*)pal->pixels + idx * 4;
        *b = p[0];
        *g = p[1];
        *r = p[2];
        return 1;
    }
    default:
        return 0;
    }
}

/* A value that is linear on the screen, relative to the third vertex of a triangle */
typedef struct tSdl_plane {
    double origin;
    double step_x;
    double step_y;
} tSdl_plane;

/* The position of a triangle on the screen. Doubles are needed for the thin
 * triangles of a road that runs to the horizon: there the area is the
 * difference of two large and nearly equal products. */
typedef struct tSdl_triangle {
    double x[3];
    double y[3];
    double area;
} tSdl_triangle;

static tSdl_plane sdlMakePlane(const tSdl_triangle* tri, double a0, double a1, double a2) {
    tSdl_plane plane;

    a0 -= a2;
    a1 -= a2;
    plane.origin = a2;
    plane.step_x = (a0 * (tri->y[1] - tri->y[2]) + a1 * (tri->y[2] - tri->y[0])) / tri->area;
    plane.step_y = (a0 * (tri->x[2] - tri->x[1]) + a1 * (tri->x[0] - tri->x[2])) / tri->area;
    return plane;
}

static double sdlPlaneValue(const tSdl_plane* plane, double dx, double dy) {
    return plane->origin + dx * plane->step_x + dy * plane->step_y;
}

static int sdlTexelIndex(double value, int size, br_token wrap) {
    int i = (int)value;

    if (i > value) {
        i -= 1;
    }
    if (wrap == BRT_WRAP) {
        if ((size & (size - 1)) == 0) {
            return i & (size - 1);
        }
        i %= size;
        return i < 0 ? i + size : i;
    }
    if (wrap == BRT_MIRROR) {
        i %= 2 * size;
        if (i < 0) {
            i += 2 * size;
        }
        return i >= size ? 2 * size - 1 - i : i;
    }
    return i < 0 ? 0 : i >= size ? size - 1 : i;
}

static float sdlLimitColour(double value) {
    return value < 0.0 ? 0.f : value > 255.0 ? 255.f : (float)value;
}

/*
 * Draws a triangle with texture, light, depth, colour key, fog and opacity.
 * The vertices have comp_f: C_SX, C_SY (pixels), C_SZ (depth), C_W, C_U, C_V,
 * and comp_i: C_R, C_G, C_B (0..255) if they are smooth.
 */
static void C2_HOOK_CDECL sdlTriangleRender(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    br_primitive_state_sdl* state = ((local_block_sdl*)block)->state;
    br_uint_32 flags = state->prim.flags;
    br_buffer_stored_sdl* tex = (br_buffer_stored_sdl*)state->prim.colour_map;
    br_buffer_stored_sdl* shade = (br_buffer_stored_sdl*)state->prim.index_shade;
    br_device_pixelmap* colour_pm = state->out.pixelmap;
    br_device_pixelmap* depth_pm = state->out.depth;
    br_device_pixelmap* tpm = tex != NULL ? tex->pm : NULL;
    br_device_pixelmap* spm;
    tSdl_triangle tri;
    tSdl_plane z_plane, w_plane, u_plane, v_plane, r_plane, g_plane, b_plane, i_plane;
    struct {
        double top, bottom, x, slope;
    } edges[3];
    const brp_vertex* v[3];
    double rhw[3];
    double w = 1.0;
    float opacity;
    float flat_r = 0.f, flat_g = 0.f, flat_b = 0.f;
    float fog_r = 0.f, fog_g = 0.f, fog_b = 0.f, fog_scale = 0.f;
    int smooth = (flags & PRIMF_SMOOTH) != 0;
    int perspective, on_screen, fog, write_depth;
    int count_edges;
    int y, y_start, y_end;
    int i;

    if (colour_pm == NULL || colour_pm->pm_pixels == NULL) {
        return;
    }
    if (tpm != NULL && (tpm->pm_width <= 0 || tpm->pm_height <= 0 || tpm->pm_pixels == NULL)) {
        return;
    }
    v[0] = v0;
    v[1] = v1;
    v[2] = v2;
    for (i = 0; i < 3; i++) {
        tri.x[i] = v[i]->comp_f[C_SX];
        tri.y[i] = v[i]->comp_f[C_SY];
    }
    tri.area = (tri.y[1] - tri.y[2]) * (tri.x[0] - tri.x[2]) + (tri.x[2] - tri.x[1]) * (tri.y[0] - tri.y[2]);
    if (fabs(tri.area) < 0.0001) {
        return;
    }

    /* The rows whose centre lies in the triangle */
    y_start = (int)ceil(fmin(tri.y[0], fmin(tri.y[1], tri.y[2])) - 0.5);
    y_end = (int)floor(fmax(tri.y[0], fmax(tri.y[1], tri.y[2])) - 0.5);
    y_start = SDL_max(y_start, colour_pm->pm_base_y);
    y_end = SDL_min(y_end, colour_pm->pm_base_y + colour_pm->pm_height - 1);
    if (y_start > y_end) {
        return;
    }

    /* Flat elements (orthographic, W == 1) never participate in the depth buffer. */
    on_screen = fabsf(v0->comp_f[C_W] - 1.f) < 1e-3f && fabsf(v1->comp_f[C_W] - 1.f) < 1e-3f
        && fabsf(v2->comp_f[C_W] - 1.f) < 1e-3f;
    if (on_screen || (depth_pm != NULL && depth_pm->pm_pixels == NULL)) {
        depth_pm = NULL;
    }
    write_depth = !(flags & PRIMF_BLEND);

    opacity = 1.f;
    if (flags & PRIMF_BLEND) {
        /* retail passes opacity on a 0..256 scale */
        opacity = state->prim.alpha_val > 1.f ? state->prim.alpha_val / 256.f : state->prim.alpha_val;
        opacity = SDL_clamp(opacity, 0.f, 1.f);
    }

    count_edges = 0;
    for (i = 0; i < 3; i++) {
        int from = i;
        int to = (i + 1) % 3;

        if (tri.y[from] > tri.y[to]) {
            from = to;
            to = i;
        }
        if (tri.y[from] != tri.y[to]) {
            edges[count_edges].top = tri.y[from];
            edges[count_edges].bottom = tri.y[to];
            edges[count_edges].x = tri.x[from];
            edges[count_edges].slope = (tri.x[to] - tri.x[from]) / (tri.y[to] - tri.y[from]);
            count_edges += 1;
        }
    }

    /* C_SZ comes from z/w, and that is linear on the screen. The texture
     * coordinates are not, but u/w, v/w and 1/w are. */
    z_plane = sdlMakePlane(&tri, v0->comp_f[C_SZ], v1->comp_f[C_SZ], v2->comp_f[C_SZ]);
    perspective = !on_screen && v0->comp_f[C_W] > 1e-4f && v1->comp_f[C_W] > 1e-4f && v2->comp_f[C_W] > 1e-4f
        && (fabsf(v0->comp_f[C_W] - v1->comp_f[C_W]) > 1e-4f || fabsf(v1->comp_f[C_W] - v2->comp_f[C_W]) > 1e-4f);
    for (i = 0; i < 3; i++) {
        rhw[i] = perspective ? 1.0 / v[i]->comp_f[C_W] : 1.0;
    }
    w_plane = sdlMakePlane(&tri, rhw[0], rhw[1], rhw[2]);
    if (tpm != NULL) {
        u_plane = sdlMakePlane(&tri, v0->comp_f[C_U] * rhw[0] * tpm->pm_width,
            v1->comp_f[C_U] * rhw[1] * tpm->pm_width, v2->comp_f[C_U] * rhw[2] * tpm->pm_width);
        v_plane = sdlMakePlane(&tri, v0->comp_f[C_V] * rhw[0] * tpm->pm_height,
            v1->comp_f[C_V] * rhw[1] * tpm->pm_height, v2->comp_f[C_V] * rhw[2] * tpm->pm_height);
    } else {
        u_plane = v_plane = w_plane;
    }

    /* Component 10 is the light of a shade table or the opacity. */
    spm = tpm != NULL && tpm->pm_type == BR_PMT_INDEX_8 && shade != NULL && !(flags & PRIMF_BLEND) ? shade->pm : NULL;
    if (spm != NULL && spm->pm_pixels == NULL) {
        spm = NULL;
    }
    if (spm != NULL) {
        i_plane = sdlMakePlane(&tri, v0->comp_f[C_I], v1->comp_f[C_I], v2->comp_f[C_I]);
    } else {
        i_plane = w_plane;
    }
    if (smooth) {
        r_plane = sdlMakePlane(&tri, v0->comp_i[C_R], v1->comp_i[C_R], v2->comp_i[C_R]);
        g_plane = sdlMakePlane(&tri, v0->comp_i[C_G], v1->comp_i[C_G], v2->comp_i[C_G]);
        b_plane = sdlMakePlane(&tri, v0->comp_i[C_B], v1->comp_i[C_B], v2->comp_i[C_B]);
    } else {
        /* Only smooth blocks have integer colours. The constant colour of the
         * others is a float (SurfaceColourUnlit/Lit). */
        r_plane = g_plane = b_plane = w_plane;
        flat_r = sdlLimitColour(v0->comp_f[C_R]);
        flat_g = sdlLimitColour(v0->comp_f[C_G]);
        flat_b = sdlLimitColour(v0->comp_f[C_B]);
    }

    fog = state->prim.fog_type == BRT_LINEAR && !on_screen && state->prim.fog_max > state->prim.fog_min
        && fmaxf(v0->comp_f[C_W], fmaxf(v1->comp_f[C_W], v2->comp_f[C_W])) > state->prim.fog_min;
    if (fog) {
        fog_r = BR_RED(state->prim.fog_colour) * 31 / 255.f;
        fog_g = BR_GRN(state->prim.fog_colour) * 63 / 255.f;
        fog_b = BR_BLU(state->prim.fog_colour) * 31 / 255.f;
        fog_scale = 1.f / (state->prim.fog_max - state->prim.fog_min);
        w = v0->comp_f[C_W];
    }

    for (y = y_start; y <= y_end; y++) {
        br_uint_16* depth_row = depth_pm != NULL ? (br_uint_16*)((br_uint_8*)depth_pm->pm_pixels + y * depth_pm->pm_row_bytes) : NULL;
        br_uint_16* colour_row = (br_uint_16*)((br_uint_8*)colour_pm->pm_pixels + y * colour_pm->pm_row_bytes);
        double centre_y = y + 0.5;
        double left = 1e9;
        double right = -1e9;
        double dx, dy;
        double z, rw, u, tv, light_r, light_g, light_b, light_i;
        int x, x_start, x_end;

        for (i = 0; i < count_edges; i++) {
            if (centre_y >= edges[i].top && centre_y <= edges[i].bottom) {
                double edge_x = edges[i].x + (centre_y - edges[i].top) * edges[i].slope;

                left = SDL_min(left, edge_x);
                right = SDL_max(right, edge_x);
            }
        }
        if (left > right) {
            continue;
        }
        left = SDL_max(left, (double)colour_pm->pm_base_x);
        right = SDL_min(right, (double)(colour_pm->pm_base_x + colour_pm->pm_width));
        x_start = (int)ceil(left - 0.5);
        x_end = (int)floor(right - 0.5);
        if (x_start > x_end) {
            continue;
        }

        dx = x_start + 0.5 - tri.x[2];
        dy = centre_y - tri.y[2];
        z = sdlPlaneValue(&z_plane, dx, dy);
        rw = sdlPlaneValue(&w_plane, dx, dy);
        u = sdlPlaneValue(&u_plane, dx, dy);
        tv = sdlPlaneValue(&v_plane, dx, dy);
        light_r = sdlPlaneValue(&r_plane, dx, dy);
        light_g = sdlPlaneValue(&g_plane, dx, dy);
        light_b = sdlPlaneValue(&b_plane, dx, dy);
        light_i = sdlPlaneValue(&i_plane, dx, dy);

        for (x = x_start; x <= x_end; x++, z += z_plane.step_x, rw += w_plane.step_x, u += u_plane.step_x, tv += v_plane.step_x,
                light_r += r_plane.step_x, light_g += g_plane.step_x, light_b += b_plane.step_x, light_i += i_plane.step_x) {
            /* The colour in units of the 565 screen, and its opacity */
            float r, g, b;
            float a = opacity;
            br_uint_16 depth = 0;

            if (depth_row != NULL) {
                /* C_SZ is already in units of the depth buffer. */
                depth = (br_uint_16)SDL_clamp(z, 0.0, 65534.0);
                if (depth >= depth_row[x]) {
                    continue;
                }
            }
            if (perspective) {
                w = 1.0 / rw;
            }

            if (tpm != NULL) {
                double scale = perspective ? w : 1.0;
                int texel_x = sdlTexelIndex(u * scale, tpm->pm_width, state->prim.map_width_limit);
                int texel_y = sdlTexelIndex(tv * scale, tpm->pm_height, state->prim.map_height_limit);
                const br_uint_8* row = (const br_uint_8*)tpm->pm_pixels + texel_y * tpm->pm_row_bytes;

                if (tpm->pm_type == BR_PMT_INDEX_8) {
                    unsigned int red, green, blue;
                    int index = row[texel_x];

                    if (index != 0 && spm != NULL) {
                        /* retail pentprim: one row with 256 entries per level of light */
                        int level = SDL_clamp((int)light_i, 0, spm->pm_height - 1);

                        if (index < spm->pm_width) {
                            index = ((const br_uint_8*)spm->pm_pixels)[level * spm->pm_row_bytes + index];
                        }
                    }
                    if (index == 0) {
                        /* transparent */
                        continue;
                    }
                    if (!sdlPaletteLookup(tpm->pm_map, (unsigned char)index, &red, &green, &blue)) {
                        red = green = blue = index;
                    }
                    r = red * (31 / 255.f);
                    g = green * (63 / 255.f);
                    b = blue * (31 / 255.f);
                } else if (tpm->pm_type == BR_PMT_RGBA_4444) {
                    unsigned int texel = ((const br_uint_16*)row)[texel_x];

                    a *= (texel >> 12) / 15.f;
                    if (a <= 0.002f || (texel & 0xfff) == 0xf0f) {
                        /* transparent, or the colour key */
                        continue;
                    }
                    r = ((texel >> 8) & 0xf) * (31 / 15.f);
                    g = ((texel >> 4) & 0xf) * (63 / 15.f);
                    b = (texel & 0xf) * (31 / 15.f);
                    if (smooth && (flags & PRIMF_MODULATE)) {
                        r *= sdlLimitColour(light_r) / 255.f;
                        g *= sdlLimitColour(light_g) / 255.f;
                        b *= sdlLimitColour(light_b) / 255.f;
                    }
                } else {
                    unsigned int texel = ((const br_uint_16*)row)[texel_x];

                    if (texel == 0xf81f) {
                        /* the colour key */
                        continue;
                    }
                    r = (float)(texel >> 11);
                    g = (float)((texel >> 5) & 0x3f);
                    b = (float)(texel & 0x1f);
                    if (smooth) {
                        r *= sdlLimitColour(light_r) / 255.f;
                        g *= sdlLimitColour(light_g) / 255.f;
                        b *= sdlLimitColour(light_b) / 255.f;
                    }
                }
            } else {
                r = (smooth ? sdlLimitColour(light_r) : flat_r) * (31 / 255.f);
                g = (smooth ? sdlLimitColour(light_g) : flat_g) * (63 / 255.f);
                b = (smooth ? sdlLimitColour(light_b) : flat_b) * (31 / 255.f);
            }

            if (fog) {
                /* C_W is the distance to the camera. */
                float part = SDL_clamp(((float)w - state->prim.fog_min) * fog_scale, 0.f, 1.f);

                r += (fog_r - r) * part;
                g += (fog_g - g) * part;
                b += (fog_b - b) * part;
            }
            if (a < 1.f) {
                unsigned int old = colour_row[x];

                r = r * a + (old >> 11) * (1.f - a);
                g = g * a + ((old >> 5) & 0x3f) * (1.f - a);
                b = b * a + (old & 0x1f) * (1.f - a);
            }
            colour_row[x] = (br_uint_16)((unsigned int)(r + .01f) << 11 | (unsigned int)(g + .01f) << 5 | (unsigned int)(b + .01f));
            if (depth_row != NULL && write_depth) {
                depth_row[x] = depth;
            }
        }
    }
}

static br_error C2_HOOK_CDECL state_renderBegin(br_primitive_state_sdl* self, brp_block** blocks, br_boolean* block_changed, br_boolean* ranges_changed, br_boolean no_render, br_int_32 subdivide_tolerance) {
    local_block_sdl* lb;
    br_uint_32 flags;

    (void)subdivide_tolerance;
    *ranges_changed = 1;

    flags = self->prim.flags;
    if (self->prim.colour_map != NULL) {
        flags |= PRIMF_TEXTURE_BUFFER;
    }
    if (self->out.depth != NULL) {
        flags |= PRIMF_DEPTH_BUFFER;
    }
    /* Shade tables share component 10 with alpha; only use them when the
     * primitive is not alpha-blended (matches the retail block selection). */
    if (self->prim.index_shade != NULL && !(flags & PRIMF_BLEND)) {
        flags |= PRIMF_SHADE_TABLE;
    }

    /* map_transform is now applied by softrend geometry pipeline (mapping.c), not here.
     * Keep cache as identity for any legacy debug code. */
    self->cache.map_transform[0][0] = 1.0f; self->cache.map_transform[0][1] = 0.0f;
    self->cache.map_transform[1][0] = 0.0f; self->cache.map_transform[1][1] = 1.0f;
    self->cache.map_transform[2][0] = 0.0f; self->cache.map_transform[2][1] = 0.0f;

    /* Invalidate cached block if texture or flags changed */
    if (self->cache.last_type == BRT_TRIANGLE) {
        lb = (local_block_sdl*)self->cache.last_block;
        if (lb->sig == flags) {
            *blocks = &lb->p;
            /* MUST still report changed: softrend gates its per-group
             * scratch allocation (temp faces/vertices/counters, sized for
             * the current group, plus the vertex_heap_pointers memset used
             * by bucket sharing) on block_changed. Reporting 0 reuses a
             * previous group's scratch: out-of-bounds temp writes when the
             * group is bigger (memory corruption, holes that move with the
             * camera) and stale shared heap vertices (stretched triangles,
             * wrong colours). Reusing the block object itself is still fine
             * (no leak); only the refresh signal matters. */
            *block_changed = 1;
            (void)no_render;
            return 0;
        }
        /* Texture/flags changed - fall through to create new block */
    }

    lb = BrResAllocate(self, sizeof(*lb), BR_MEMORY_OBJECT);
    if (lb == NULL) {
        return SDL_PRIM_UNSUPPORTED;
    }
    lb->sig = flags;
    lb->p.render = (brp_render_fn*)sdlTriangleRender;
    lb->p.chain = NULL;
    lb->p.type = BRT_TRIANGLE;
    lb->p.flags = 0;
    if (flags & PRIMF_BLEND) {
        lb->p.flags |= BR_PRIMF_BLENDED;
    }
    if (flags & PRIMF_SMOOTH) {
        lb->p.constant_components = 0;
        lb->p.vertex_components = CM_SX | CM_SY | CM_SZ | CM_U | CM_V | CM_W | CM_R | CM_G | CM_B;
        lb->p.convert_mask_f = CM_SX | CM_SY | CM_SZ | CM_U | CM_V | CM_W;
        lb->p.convert_mask_i = CM_R | CM_G | CM_B;
        lb->p.constant_mask = 0;
    } else {
        lb->p.constant_components = CM_R | CM_G | CM_B;
        lb->p.vertex_components = CM_SX | CM_SY | CM_SZ | CM_U | CM_V | CM_W;
        lb->p.convert_mask_f = CM_SX | CM_SY | CM_SZ | CM_U | CM_V | CM_W;
        lb->p.convert_mask_i = 0;
        lb->p.constant_mask = CM_R | CM_G | CM_B;
    }
    if (flags & PRIMF_BLEND) {
        lb->p.flags |= BR_PRIMF_BLENDED;
        /* softrend's SurfaceAlpha fills comp[C_A] from the material opacity */
        lb->p.constant_components |= CM_A;
        lb->p.constant_mask |= CM_A;
    }
    if (flags & PRIMF_SHADE_TABLE) {
        /* softrend's SurfaceIndexLit fills comp[C_I]; interpolate it and use
         * it as the shade-table row. */
        lb->p.vertex_components |= CM_I;
        lb->p.convert_mask_f |= CM_I;
    }
    lb->p.subdivide_tolerance = 0;
    lb->state = self;

    self->cache.last_block = lb;
    self->cache.last_type = BRT_TRIANGLE;
    *blocks = &lb->p;
    *block_changed = 1;
    (void)no_render;
    return 0;
}

static br_error C2_HOOK_CDECL state_renderEnd(br_primitive_state_sdl* self, brp_block* block) {
    (void)self; (void)block;
    return 0;
}

static br_error C2_HOOK_CDECL state_rangesQueryF(br_primitive_state_sdl* self, br_float* dest, br_float* src, br_int_32 size) {
    br_device_pixelmap* pm = self->out.pixelmap;
    int i;
    float w = 320.f, h = 240.f;
    int base_x = 0, base_y = 0;

    if (pm != NULL) {
        w = pm->pm_width / 2.f;
        h = pm->pm_height / 2.f;
        base_x = pm->pm_base_x;
        base_y = pm->pm_base_y;
    }

    for (i = 0; i < size && i < 16; i++) {
        dest[i] = 0.f;
        src[i] = 1.f;
    }
    if (size > C_SX) {
        dest[C_SX] = base_x + w;
        src[C_SX] = w;
    }
    if (size > C_SY) {
        dest[C_SY] = base_y + h;
        src[C_SY] = -h;
    }
    if (size > C_SZ) {
        /* Match retail BRender depth convention: comp_f[C_SZ] = 32767 - 32767*(z/w) + gScreenZOffset,
         * so C_SZ lands directly in 16-bit depth-buffer units (near=0, far=65534).
         * gScreenZOffset is then a tiny depth-buffer-unit bias instead of an NDC shift. */
        dest[C_SZ] = 32767.f;
        src[C_SZ] = -32767.f;
    }
    if (size > C_U) {
        dest[C_U] = 0.f;
        src[C_U] = 1.f;
    }
    if (size > C_V) {
        dest[C_V] = 0.f;
        src[C_V] = 1.f;
    }
    if (size > C_R) {
        dest[C_R] = 0.f;
        src[C_R] = 255.f;
    }
    if (size > C_G) {
        dest[C_G] = 0.f;
        src[C_G] = 255.f;
    }
    if (size > C_B) {
        dest[C_B] = 0.f;
        src[C_B] = 255.f;
    }
    if (size > C_I) {
        float index_scale = 255.f;

        /* Match the retail primitive library: a shade table maps the
         * interpolated lighting value onto row 0..height-1. */
        if (self->prim.index_shade != NULL && !(self->prim.flags & PRIMF_BLEND)) {
            br_buffer_stored_sdl* shade = (br_buffer_stored_sdl*)self->prim.index_shade;
            if (shade->pm != NULL && shade->pm->pm_height > 0) {
                index_scale = (float)(shade->pm->pm_height - 1);
            }
        }
        dest[C_I] = 0.f;
        src[C_I] = index_scale;
    }
    return 0;
}

static br_error C2_HOOK_CDECL state_rangesQueryX(br_primitive_state_sdl* self, br_fixed_ls* dest, br_fixed_ls* src, br_int_32 size) {
    (void)self; (void)dest; (void)src; (void)size;
    return SDL_PRIM_UNSUPPORTED;
}

static br_error C2_HOOK_CDECL state_partQueryCapability(br_primitive_state_sdl* self, br_token part, br_int_32 index, br_token_value* tv, br_size_t size) {
    (void)self; (void)part; (void)index; (void)tv; (void)size;
    return SDL_PRIM_UNSUPPORTED;
}

static br_error C2_HOOK_CDECL state_stateQueryPerformance(br_primitive_state_sdl* self, br_fixed_lu* perf) {
    (void)self; (void)perf;
    return SDL_PRIM_UNSUPPORTED;
}

static br_primitive_state_dispatch stateSDLDispatch = {
    NULL,
    NULL,
    NULL,
    NULL,
    (void*)state_free,
    (void*)state_identifier,
    (void*)state_type,
    (void*)state_isType,
    (void*)state_device,
    (void*)state_space,
    (void*)state_templateQuery,
    (void*)state_query,
    (void*)state_queryBuffer,
    (void*)state_queryMany,
    (void*)state_queryManySize,
    (void*)state_queryAll,
    (void*)state_queryAllSize,
    (void*)state_partSet,
    (void*)state_partSetMany,
    (void*)state_partQuery,
    (void*)state_partQueryBuffer,
    (void*)state_partQueryMany,
    (void*)state_partQueryManySize,
    (void*)state_partQueryAll,
    (void*)state_partQueryAllSize,
    (void*)state_partIndexQuery,
    (void*)state_stateDefault,
    (void*)state_stateCopy,
    (void*)state_renderBegin,
    (void*)state_renderEnd,
    (void*)state_rangesQueryF,
    (void*)state_rangesQueryX,
    (void*)state_partQueryCapability,
    (void*)state_stateQueryPerformance,
};

/* =========================== primitive library =========================== */

static void C2_HOOK_CDECL lib_free(br_primitive_library_sdl* self) {
    BrObjectContainerFree((br_object_container*)self, BR_NULL_TOKEN, NULL, NULL);
    BrResFreeNoCallback(self);
}

static char* C2_HOOK_CDECL lib_identifier(br_primitive_library_sdl* self) {
    return self->identifier;
}

static br_token C2_HOOK_CDECL lib_type(br_primitive_library_sdl* self) {
    (void)self;
    return BRT_PRIMITIVE_LIBRARY;
}

static br_boolean C2_HOOK_CDECL lib_isType(br_primitive_library_sdl* self, br_token t) {
    (void)self;
    return t == BRT_PRIMITIVE_LIBRARY || t == BRT_OBJECT_CONTAINER || t == BRT_OBJECT;
}

static br_device* C2_HOOK_CDECL lib_device(br_primitive_library_sdl* self) {
    return self->device;
}

static br_int_32 C2_HOOK_CDECL lib_space(br_primitive_library_sdl* self) {
    (void)self;
    return sizeof(br_primitive_library_sdl);
}

static br_tv_template_entry libNullTemplateEntries[1];

static br_tv_template libNullTemplate = {
    BR_ASIZE(libNullTemplateEntries),
    libNullTemplateEntries,
};

static br_tv_template* C2_HOOK_CDECL lib_templateQuery(br_primitive_library_sdl* self) {
    (void)self;
    return &libNullTemplate;
}

static br_error C2_HOOK_CDECL lib_query(br_primitive_library_sdl* self, br_uint_32* pvalue, br_token t) {
    (void)self;
    if (pvalue != NULL) {
        if (t == BRT_PARTS_U32) {
            *pvalue = BR_STATE_PRIMITIVE | BR_STATE_OUTPUT;
        } else {
            *pvalue = 0;
        }
    }
    (void)t;
    return 0;
}

static br_error C2_HOOK_CDECL lib_queryBuffer(br_primitive_library_sdl* self, br_uint_32* pvalue, void* extra, br_size_t extra_size, br_token t) {
    (void)self; (void)pvalue; (void)extra; (void)extra_size; (void)t;
    return 0;
}

static br_error C2_HOOK_CDECL lib_queryMany(br_primitive_library_sdl* self, br_token_value* tv, void* extra, br_size_t extra_size, br_int_32* pcount) {
    (void)self; (void)tv; (void)extra; (void)extra_size;
    if (pcount != NULL) {
        *pcount = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL lib_queryManySize(br_primitive_library_sdl* self, br_size_t* psize, br_token_value* tv) {
    (void)self; (void)psize; (void)tv;
    if (psize != NULL) {
        *psize = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL lib_queryAll(br_primitive_library_sdl* self, br_token_value* buffer, br_size_t buffer_size) {
    (void)self; (void)buffer; (void)buffer_size;
    return 0;
}

static br_error C2_HOOK_CDECL lib_queryAllSize(br_primitive_library_sdl* self, br_size_t* psize) {
    (void)self;
    if (psize != NULL) {
        *psize = 0;
    }
    return 0;
}

static void* C2_HOOK_CDECL lib_listQuery(br_primitive_library_sdl* self) {
    return self->object_list;
}

static br_error C2_HOOK_CDECL lib_stateNew(br_primitive_library_sdl* self, br_primitive_state** pstate) {
    br_primitive_state_sdl* s;

    s = BrResAllocate(self, sizeof(*s), BR_MEMORY_OBJECT);
    if (s == NULL) {
        return SDL_PRIM_UNSUPPORTED;
    }
    s->dispatch = &stateSDLDispatch;
    s->identifier = "SDL Primitive State";
    s->device = self->device;
    s->plib = self;
    s->prim.flags = 0;
    s->prim.colour_map = NULL;
    s->prim.index_shade = NULL;
    s->prim.index_blend = NULL;
    s->prim.alpha_val = 1.f;
    s->prim.colour_type = BRT_DEFAULT;
    s->prim.map_interpolation = BRT_NONE;
    s->prim.map_width_limit = BRT_WRAP;
    s->prim.map_height_limit = BRT_WRAP;
    s->cache.last_block = NULL;
    s->cache.last_type = BR_NULL_TOKEN;

    *pstate = (br_primitive_state*)s;
    return 0;
}

static br_error C2_HOOK_CDECL lib_bufferStoredNew(br_primitive_library_sdl* self, br_buffer_stored** psm, br_token use, br_device_pixelmap* pm, br_token_value* tv) {
    return BufferStoredSDLAllocate(self, psm, use, pm, tv);
}

static br_error C2_HOOK_CDECL lib_bufferStoredAvail(br_primitive_library_sdl* self, br_int_32* pspace, br_token use, br_token_value* tv) {
    (void)self; (void)use; (void)tv;
    if (pspace != NULL) {
        *pspace = 0;
    }
    return 0;
}

static br_error C2_HOOK_CDECL lib_flush(br_primitive_library_sdl* self, br_boolean wait) {
    (void)self; (void)wait;
    return 0;
}

static br_error C2_HOOK_CDECL lib_synchronise(br_primitive_library_sdl* self, br_token sync_type, br_boolean wait) {
    (void)self; (void)sync_type; (void)wait;
    return 0;
}

static br_error C2_HOOK_CDECL lib_mask(br_primitive_library_sdl* self, br_uint_32* pmask, br_token* pt, int t_count) {
    (void)self; (void)pt; (void)t_count;
    if (pmask != NULL) {
        *pmask = 0;
    }
    return 0;
}

static br_primitive_library_dispatch libSDLDispatch = {
    NULL,
    NULL,
    NULL,
    NULL,
    (void*)lib_free,
    (void*)lib_identifier,
    (void*)lib_type,
    (void*)lib_isType,
    (void*)lib_device,
    (void*)lib_space,
    (void*)lib_templateQuery,
    (void*)lib_query,
    (void*)lib_queryBuffer,
    (void*)lib_queryMany,
    (void*)lib_queryManySize,
    (void*)lib_queryAll,
    (void*)lib_queryAllSize,
    (void*)lib_listQuery,
    (void*)_M_br_object_container_tokensMatchBegin,
    (void*)_M_br_object_container_tokensMatch,
    (void*)_M_br_object_container_tokensMatchEnd,
    (void*)_M_br_object_container_addFront,
    (void*)_M_br_object_container_removeFront,
    (void*)_M_br_object_container_remove,
    (void*)_M_br_object_container_find,
    (void*)_M_br_object_container_findMany,
    (void*)_M_br_object_container_count,
    (void*)lib_stateNew,
    (void*)lib_bufferStoredNew,
    (void*)lib_bufferStoredAvail,
    (void*)lib_flush,
    (void*)lib_synchronise,
    (void*)lib_mask,
};

br_error PrimitiveLibrarySDLAllocate(br_device* dev, br_primitive_library_sdl** ppl) {
    br_primitive_library_sdl* self;

    self = BrResAllocate(dev, sizeof(*self), BR_MEMORY_OBJECT);
    if (self == NULL) {
        return SDL_PRIM_UNSUPPORTED;
    }

    self->dispatch = &libSDLDispatch;
    self->identifier = BrResStrDup(self, "Default-Primitives-Float");
    self->device = dev;
    self->object_list = BrObjectListAllocate(dev);

    dev->dispatch->_addFront((br_object_container*)dev, (br_object*)self);

    *ppl = self;
    return 0;
}
