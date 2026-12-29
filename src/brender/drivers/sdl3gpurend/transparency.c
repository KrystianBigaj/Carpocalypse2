/*
 * Blended surfaces of a scene with a depth buffer.
 *
 * BRender puts them into its order table and draws them at the end of the
 * scene, after the opaque surfaces and from back to front. The game relies on
 * it: it adds the skid marks to the scene before the road they lie on.
 * The groups are sorted like in glrend/transparency.c.
 */
#include "drv.h"
#include "transparency.h"

#include <stdlib.h>
#include <string.h>

#define FIRST_CAPACITY 64

/* Makes room for twice as many elements. The array must not hold structures with a strict alignment. */
static void* Grow(void* old, int capacity, size_t size) {
    void* array = BrMemAllocate((capacity ? 2 * capacity : FIRST_CAPACITY) * size, BR_MEMORY_DRIVER);

    if (old) {
        memcpy(array, old, capacity * size);
        BrMemFree(old);
    }
    return array;
}

void SDL3GPUREND_Draw(HVIDEO hVideo, const sdl3_draw* draw) {
    if (draw->pipeline != hVideo->lastPipeline) {
        SDL3_BindGPUGraphicsPipeline(hVideo->currentPass, draw->pipeline);
        hVideo->lastPipeline = draw->pipeline;
    }

    if (draw->vbo != hVideo->lastVbo || draw->vboOffset != hVideo->lastVboOffset ||
        draw->ibo != hVideo->lastIbo || draw->iboOffset != hVideo->lastIboOffset) {
        SDL_GPUBufferBinding vb = { draw->vbo, (Uint32)draw->vboOffset };
        SDL3_BindGPUVertexBuffers(hVideo->currentPass, 0, &vb, 1);
        SDL_GPUBufferBinding ib = { draw->ibo, (Uint32)draw->iboOffset };
        SDL3_BindGPUIndexBuffer(hVideo->currentPass, &ib, SDL_GPU_INDEXELEMENTSIZE_16BIT);
        hVideo->lastVbo = draw->vbo;
        hVideo->lastVboOffset = draw->vboOffset;
        hVideo->lastIbo = draw->ibo;
        hVideo->lastIboOffset = draw->iboOffset;
    }

    if (draw->texture != NULL && (draw->texture != hVideo->lastTexture || draw->sampler != hVideo->lastSampler)) {
        SDL_GPUTextureSamplerBinding tsb = { draw->texture, draw->sampler };
        SDL3_BindGPUFragmentSamplers(hVideo->currentPass, SDL3GPUREND_FRAGMENT_SAMPLER_SLOT, &tsb, 1);
        hVideo->lastTexture = draw->texture;
        hVideo->lastSampler = draw->sampler;
    }

    SDL3GPUREND_PushModel(hVideo, draw->model, sizeof(shader_data_model));

    SDL3_DrawGPUIndexedPrimitives(hVideo->currentPass, draw->indexCount, 1, draw->firstIndex, 0, 0);
}

void SDL3GPUREND_QueueTransparent(HVIDEO hVideo, const struct v11group* group, const sdl3_draw* draw) {
    const br_matrix4* mv = &((const shader_data_model*)draw->model)->model_view;
    float z = 0.f;
    int i;

    if (group->nvertices == 0)
        return;
    for (i = 0; i < group->nvertices; i++) {
        const br_vector3* p = &group->vertices[i].p;

        z += p->v[0] * mv->m[0][2] + p->v[1] * mv->m[1][2] + p->v[2] * mv->m[2][2] + mv->m[3][2];
    }

    if (hVideo->transparentCount == hVideo->transparentCapacity) {
        int capacity = hVideo->transparentCapacity;

        hVideo->transparentDraws = Grow(hVideo->transparentDraws, capacity, sizeof(sdl3_draw));
        hVideo->transparentModels = Grow(hVideo->transparentModels, capacity, sizeof(shader_data_model));
        hVideo->transparentOrder = Grow(hVideo->transparentOrder, capacity, sizeof(sdl3_transparent_order));
        hVideo->transparentCapacity = capacity ? 2 * capacity : FIRST_CAPACITY;
    }
    i = hVideo->transparentCount++;
    hVideo->transparentDraws[i] = *draw;
    memcpy(&hVideo->transparentModels[i * sizeof(shader_data_model)], draw->model, sizeof(shader_data_model));
    hVideo->transparentOrder[i].depth = -z / group->nvertices;
    hVideo->transparentOrder[i].index = i;
}

/* From back to front; groups of the same depth stay in the order of the scene */
static int CompareDepth(const void* p1, const void* p2) {
    const sdl3_transparent_order* a = p1;
    const sdl3_transparent_order* b = p2;

    if (a->depth != b->depth)
        return a->depth > b->depth ? -1 : 1;
    return a->index - b->index;
}

void SDL3GPUREND_FlushTransparent(HVIDEO hVideo) {
    int count = hVideo->transparentCount;
    int i;

    if (count == 0)
        return;
    qsort(hVideo->transparentOrder, count, sizeof(hVideo->transparentOrder[0]), CompareDepth);
    for (i = 0; i < count; i++) {
        int index = hVideo->transparentOrder[i].index;
        sdl3_draw* draw = &hVideo->transparentDraws[index];

        draw->model = &hVideo->transparentModels[index * sizeof(shader_data_model)];
        SDL3GPUREND_Draw(hVideo, draw);
    }
    hVideo->transparentCount = 0;

    count = hVideo->lateReleaseCount;
    hVideo->lateReleaseCount = 0;
    for (i = 0; i < count; i++) {
        const sdl3_late_release* release = &hVideo->lateReleases[i];

        if (release->buffer)
            SDL3GPUREND_DeferFreeBuffer(hVideo, release->buffer);
        else
            SDL3GPUREND_DeferFreeImage(hVideo, release->texture, release->sampler);
    }
}

int SDL3GPUREND_ReleaseLater(HVIDEO hVideo, SDL_GPUBuffer* buffer, SDL_GPUTexture* texture, SDL_GPUSampler* sampler) {
    sdl3_late_release* release;

    if (hVideo->transparentCount == 0)
        return 0;
    if (hVideo->lateReleaseCount == hVideo->lateReleaseCapacity) {
        int capacity = hVideo->lateReleaseCapacity;

        hVideo->lateReleases = Grow(hVideo->lateReleases, capacity, sizeof(sdl3_late_release));
        hVideo->lateReleaseCapacity = capacity ? 2 * capacity : FIRST_CAPACITY;
    }
    release = &hVideo->lateReleases[hVideo->lateReleaseCount++];
    release->buffer = buffer;
    release->texture = texture;
    release->sampler = sampler;
    return 1;
}

void SDL3GPUREND_FreeTransparent(HVIDEO hVideo) {
    if (hVideo->transparentDraws) BrMemFree(hVideo->transparentDraws);
    if (hVideo->transparentModels) BrMemFree(hVideo->transparentModels);
    if (hVideo->transparentOrder) BrMemFree(hVideo->transparentOrder);
    if (hVideo->lateReleases) BrMemFree(hVideo->lateReleases);
    hVideo->transparentDraws = NULL;
    hVideo->transparentModels = NULL;
    hVideo->transparentOrder = NULL;
    hVideo->lateReleases = NULL;
    hVideo->transparentCount = hVideo->transparentCapacity = 0;
    hVideo->lateReleaseCount = hVideo->lateReleaseCapacity = 0;
}
