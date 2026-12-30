#include "renderfuncs.h"

#include "backend.h"
#include "match.h"

/* The three colours of a vertex have one byte each. */
#define VERTEX_RGB(VERTEX) (((VERTEX)->comp_i[C_R] << 8 | (VERTEX)->comp_i[C_G]) << 8 | (VERTEX)->comp_i[C_B])

/* The size of the pattern for stippled surfaces */
#define STIPPLE_SCALE 0.0625

static void QueueVertex(const brp_vertex* vertex, D3DCOLOR colour) {
    D3DTLVERTEX* queued = &gQueued_vertices[gCount_queued_vertices];

    gQueued_vertices_indices[gCount_queued_vertices_indices] = (WORD)gCount_queued_vertices;
    queued->sx = vertex->comp_f[C_SX];
    queued->sy = vertex->comp_f[C_SY];
    queued->sz = vertex->comp_f[C_SZ] / 65536.f;
    queued->rhw = 1.f / vertex->comp_f[C_W];
    queued->color = colour;
    queued->specular = 0;
    queued->tu = vertex->comp_f[C_U];
    queued->tv = vertex->comp_f[C_V];
    gCount_queued_vertices += 1;
    gCount_queued_vertices_indices += 1;
}

/* The pattern lies on the screen, not on the surface. */
static void QueueStippledVertex(const brp_vertex* vertex, D3DCOLOR colour) {
    D3DTLVERTEX* queued = &gQueued_vertices[gCount_queued_vertices];

    QueueVertex(vertex, colour);
    queued->tu = (float)(queued->sx * STIPPLE_SCALE);
    queued->tv = (float)(queued->sy * STIPPLE_SCALE);
}

static void FinishTriangle(void) {
    gPrimitive_type = D3DPT_TRIANGLELIST;
    if (gCount_queued_vertices > 100) {
        FUN_10007140();
    }
}

// FUNCTION: D3D 0x100080e0
void C2_HOOK_CDECL PointRender_d3d_RGB_555(brp_block* block, brp_vertex* v0) {
    gINT_1001bbc4 += 1;
    gINT_1001dc2c = gCount_queued_vertices;
    QueueVertex(v0, (VERTEX_RGB(v0) + gCOLOUR_100156e8) | gDWORD_1001dc24);
    gPrimitive_type = D3DPT_POINTLIST;
    if (gCount_queued_vertices_indices > 100) {
        FUN_10007140();
    }
}

// FUNCTION: D3D 0x10007f80
void C2_HOOK_CDECL LineRender_d3d(brp_block* block, brp_vertex* v0, brp_vertex* v1) {
    gINT_1001bbc4 += 1;
    QueueVertex(v0, 0xff000000 | VERTEX_RGB(v0));
    gINT_1001dc2c = gCount_queued_vertices;
    QueueVertex(v1, 0xff000000 | VERTEX_RGB(v0));
    gPrimitive_type = D3DPT_LINELIST;
    if (gCount_queued_vertices_indices > 100) {
        FUN_10007140();
    }
}

// FUNCTION: D3D 0x10007030
void C2_HOOK_CDECL FUN_10007030(brp_block_d3d* block) {
    QUEUE_RENDER_STATE(1, gDWORD_1001bbb4);
    QUEUE_RENDER_STATE(9, 2);
    QUEUE_RENDER_STATE(0x15, 2);
}

// FUNCTION: D3D 0x10007080
void C2_HOOK_CDECL FUN_10007080(brp_block_d3d* block) {
    QUEUE_RENDER_STATE(1, gDWORD_1001bbb0);
    QUEUE_RENDER_STATE(0x15, gINT_1001bbf0);
    QUEUE_RENDER_STATE(4, 0);
}

// FUNCTION: D3D 0x100070e0
void C2_HOOK_CDECL FUN_100070e0(brp_block_d3d* block) {
    QUEUE_RENDER_STATE(1, gDWORD_1001bbb0);
    QUEUE_RENDER_STATE(0x15, gINT_1001bbf0);
    /* Without the flag, the original adds a state here, too, but leaves its type as it was. */
    if (gRegister_flags & 8) {
        QUEUE_RENDER_STATE(4, 1);
    }
}

// FUNCTION: D3D 0x10007690
void C2_HOOK_CDECL FUN_10007690(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    gINT_1001bbc4 += 1;
    QueueVertex(v0, VERTEX_RGB(v0) | gCOLOUR_100156e8);
    QueueVertex(v1, VERTEX_RGB(v1) | gCOLOUR_100156e8);
    QueueVertex(v2, VERTEX_RGB(v2) | gCOLOUR_100156e8);
    FinishTriangle();
}

// FUNCTION: D3D 0x10007850
void C2_HOOK_CDECL FUN_10007850(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    gINT_1001bbc4 += 1;
    QueueVertex(v0, VERTEX_RGB(v0) | gCOLOUR_100156e8);
    QueueVertex(v1, VERTEX_RGB(v0) | gCOLOUR_100156e8);
    QueueVertex(v2, VERTEX_RGB(v0) | gCOLOUR_100156e8);
    FinishTriangle();
}

// FUNCTION: D3D 0x10007a00
void C2_HOOK_CDECL FUN_10007a00(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    gINT_1001bbc4 += 1;
    QueueVertex(v0, gCOLOUR_100156e8 | 0xffffff);
    QueueVertex(v1, gCOLOUR_100156e8 | 0xffffff);
    QueueVertex(v2, gCOLOUR_100156e8 | 0xffffff);
    FinishTriangle();
}

// FUNCTION: D3D 0x10007ba0
void C2_HOOK_CDECL FUN_10007ba0(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    gINT_1001bbc4 += 1;
    QueueStippledVertex(v0, VERTEX_RGB(v0) | gCOLOUR_100156e8);
    QueueStippledVertex(v1, VERTEX_RGB(v1) | gCOLOUR_100156e8);
    QueueStippledVertex(v2, VERTEX_RGB(v2) | gCOLOUR_100156e8);
    FinishTriangle();
}

// FUNCTION: D3D 0x10007da0
void C2_HOOK_CDECL FUN_10007da0(brp_block* block, brp_vertex* v0, brp_vertex* v1, brp_vertex* v2) {
    gINT_1001bbc4 += 1;
    QueueStippledVertex(v0, VERTEX_RGB(v0) | gCOLOUR_100156e8);
    QueueStippledVertex(v1, VERTEX_RGB(v0) | gCOLOUR_100156e8);
    QueueStippledVertex(v2, VERTEX_RGB(v0) | gCOLOUR_100156e8);
    FinishTriangle();
}
