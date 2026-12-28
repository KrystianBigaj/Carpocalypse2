#ifndef CARPOCALYPSE2_GENCLIP_H
#define CARPOCALYPSE2_GENCLIP_H

#include "c2_hooks.h"

#include "brender/br_types.h"

br_clip_result C2_HOOK_CDECL PixelmapPointClip(br_point* out, br_point* in, br_pixelmap* pm);

br_clip_result C2_HOOK_CDECL PixelmapLineClip(br_point* s_out, br_point* e_out, br_point* s_in, br_point* e_in, br_pixelmap* pm);

#ifndef CARPOCALYPSE2_MATCHING
typedef void tPixelmap_plot_cbfn(void* context, int x, int y);

void PixelmapLineDraw(const br_point* start, const br_point* end, tPixelmap_plot_cbfn* plot, void* context);
#endif

br_clip_result C2_HOOK_CDECL PixelmapRectangleClip(br_rectangle* out, br_rectangle* in, br_pixelmap* pm);

br_clip_result C2_HOOK_CDECL PixelmapRectangleClipTwo(br_rectangle* r_out, br_point* p_out, br_rectangle* r_in, br_point* p_in, br_pixelmap* pm_dst, br_pixelmap* pm_src);

br_clip_result C2_HOOK_CDECL PixelmapCopyBitsClip(br_rectangle* r_out, br_point* p_out, br_rectangle* r_in, br_point* p_in, br_pixelmap* pm);

#endif // CARPOCALYPSE2_GENCLIP_H