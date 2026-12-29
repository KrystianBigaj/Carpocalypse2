#ifndef TRANSPARENCY_H_
#define TRANSPARENCY_H_

#include "video.h"

struct v11group;

/* Draws a group of faces now. */
void SDL3GPUREND_Draw(HVIDEO hVideo, const sdl3_draw* draw);

/* Draws a blended group of faces after the opaque ones of the scene. */
void SDL3GPUREND_QueueTransparent(HVIDEO hVideo, const struct v11group* group, const sdl3_draw* draw);

/* Draws the blended groups that are waiting, from back to front. */
void SDL3GPUREND_FlushTransparent(HVIDEO hVideo);

/* Nonzero: the buffer or texture is released after the blended groups that may still need it. */
int SDL3GPUREND_ReleaseLater(HVIDEO hVideo, SDL_GPUBuffer* buffer, SDL_GPUTexture* texture, SDL_GPUSampler* sampler);

void SDL3GPUREND_FreeTransparent(HVIDEO hVideo);

#endif /* TRANSPARENCY_H_ */
