/*
 * smackw32 compatibility layer backed by libsmacker.
 *
 * The retail game links against RAD Game Tools' proprietary smackw32.dll to
 * play its .SMK cutscene videos. This module implements the same API surface
 * (see include/smack.h) on top of the LGPL-licensed libsmacker decoder, so the
 * intro/logos/opening animations can play on platforms where RAD's DLL cannot
 * be used.
 *
 * Semantics follow RAD's library, as driven by the cutscene module:
 * SmackToBuffer() tells where the frames go, SmackDoFrame() puts the current
 * frame there, SmackNextFrame() moves on to the next frame (and reports its
 * palette, if it has a new one), and SmackWait() returns the milliseconds
 * remaining until the current frame is due. The sound of the movie is decoded
 * at once when the movie is opened, and played through SDL.
 */

#include "smack.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <string.h>

#include "smacker.h"

#define SMACK_MAX_HANDLES 4

typedef struct {
    int active;
    smk smk_file;
    unsigned long frame_index;
    double ns_per_frame;
    int started;                /* the clock runs from the first frame on */
    Uint64 start_time;
    SDL_AudioStream* sound;
    unsigned char* target;      /* set by SmackToBuffer */
    unsigned int target_x;
    unsigned int target_y;
    unsigned int target_pitch;
    unsigned int target_height;
} smack_internal;

static struct _SMACK gSmacks[SMACK_MAX_HANDLES];
static smack_internal gSmackInternals[SMACK_MAX_HANDLES];

static smack_internal* smack_internal_from_handle(HSMACK handle) {
    int i;

    for (i = 0; i < SMACK_MAX_HANDLES; i++) {
        if (handle == &gSmacks[i] && gSmackInternals[i].active) {
            return &gSmackInternals[i];
        }
    }
    return NULL;
}

/* Refresh the RAD-visible struct from the decoder state. */
static void smack_sync_frame(struct _SMACK* handle, smack_internal* si) {
    const unsigned char* pal;

    handle->NewPalette = 0;
    pal = smk_get_palette(si->smk_file);
    if (pal != NULL && memcmp(handle->Palette, pal, 768) != 0) {
        memcpy(handle->Palette, pal, 768);
        handle->NewPalette = 1;
    }
    handle->FrameNum = (unsigned int)si->frame_index;
}

/* Decodes the whole first sound track and gets it ready to be played. */
static SDL_AudioStream* smack_open_sound(smk smk_file) {
    SDL_AudioStream* stream;
    SDL_AudioSpec spec;
    unsigned char track_mask;
    unsigned char channels[7];
    unsigned char bit_depths[7];
    unsigned long rates[7];
    unsigned long size;
    char result;

    if (smk_info_audio(smk_file, &track_mask, channels, bit_depths, rates) != 0 || !(track_mask & SMK_AUDIO_TRACK_0)) {
        return NULL;
    }
    spec.format = bit_depths[0] == 16 ? SDL_AUDIO_S16LE : SDL_AUDIO_U8;
    spec.channels = channels[0];
    spec.freq = (int)rates[0];
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (stream == NULL) {
        return NULL;
    }
    smk_enable_all(smk_file, SMK_AUDIO_TRACK_0);
    result = smk_first(smk_file);
    while (result == SMK_MORE || result == SMK_LAST) {
        size = smk_get_audio_size(smk_file, 0);
        if (size != 0) {
            SDL_PutAudioStreamData(stream, smk_get_audio(smk_file, 0), (int)size);
        }
        if (result == SMK_LAST) {
            break;
        }
        result = smk_next(smk_file);
    }
    SDL_FlushAudioStream(stream);
    return stream;
}

int SMACK_STDCALL SmackSoundUseMSS(SMACK_HDIGDRIVER hDrv) {
    (void)hDrv;
    /* The sound goes through SDL. */
    return -1;
}

int SMACK_STDCALL SmackSoundUseDirectSound(SMACK_HWND hWnd) {
    (void)hWnd;
    /* The sound goes through SDL. */
    return -1;
}

unsigned int SMACK_STDCALL SmackUseMMX(unsigned int flag) {
    (void)flag;
    return 1;
}

HSMACK SMACK_STDCALL SmackOpen(const char* path, unsigned int uFlags, unsigned int uExtraBuffers) {
    FILE* f;
    smk s;
    unsigned long width, height;
    unsigned long frame_number, frame_count;
    double us_per_frame;
    unsigned char mode;
    smack_internal* si;
    struct _SMACK* handle;
    int i;

    (void)uExtraBuffers;
    f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    /* NOTE: libsmacker takes ownership of the FILE*; smk_close() closes it
     * (immediately in memory mode, on close in disk mode). */
    mode = (uFlags & SMACKPRELOADALL) ? SMK_MODE_MEMORY : SMK_MODE_DISK;
    s = smk_open_filepointer(f, mode);
    if (s == NULL) {
        return NULL;
    }

    for (i = 0; i < SMACK_MAX_HANDLES; i++) {
        if (!gSmackInternals[i].active) {
            break;
        }
    }
    if (i == SMACK_MAX_HANDLES) {
        smk_close(s);
        return NULL;
    }

    width = 0;
    height = 0;
    frame_count = 0;
    us_per_frame = 0.0;
    frame_number = 0;
    if (smk_info_all(s, &frame_number, &frame_count, &us_per_frame) != 0
            || smk_info_video(s, &width, &height, NULL) != 0) {
        smk_close(s);
        return NULL;
    }

    si = &gSmackInternals[i];
    memset(si, 0, sizeof(*si));
    if (uFlags & SMACKTRACKS) {
        si->sound = smack_open_sound(s);
    }
    smk_enable_all(s, SMK_VIDEO_TRACK);
    if (smk_first(s) < 0) {
        SDL_DestroyAudioStream(si->sound);
        smk_close(s);
        return NULL;
    }
    si->active = 1;
    si->smk_file = s;
    si->ns_per_frame = us_per_frame * 1000.0;

    handle = &gSmacks[i];
    memset(handle, 0, sizeof(*handle));
    handle->Version = 2;
    handle->Width = (unsigned int)width;
    handle->Height = (unsigned int)height;
    handle->Frames = (unsigned int)frame_count;
    handle->MSPerFrame = (us_per_frame > 0.0) ? (unsigned int)(us_per_frame / 1000.0) : 67u;
    if (handle->MSPerFrame == 0) {
        handle->MSPerFrame = 1;
    }
    handle->OpenFlags = uFlags;
    smack_sync_frame(handle, si);
    handle->NewPalette = 1;

    return handle;
}

void SMACK_STDCALL SmackClose(HSMACK handle) {
    smack_internal* si;

    si = smack_internal_from_handle(handle);
    if (si == NULL) {
        return;
    }
    SDL_DestroyAudioStream(si->sound);
    si->sound = NULL;
    smk_close(si->smk_file);
    si->active = 0;
    si->smk_file = NULL;
}

unsigned int SMACK_STDCALL SmackDoFrame(HSMACK handle) {
    smack_internal* si;
    const unsigned char* src;
    unsigned int row;
    unsigned int row_count;
    unsigned int width;

    si = smack_internal_from_handle(handle);
    if (si == NULL) {
        return 0;
    }
    if (!si->started) {
        si->started = 1;
        si->start_time = SDL_GetTicksNS();
        if (si->sound != NULL) {
            SDL_ResumeAudioStreamDevice(si->sound);
        }
    }
    src = smk_get_video(si->smk_file);
    if (src == NULL || si->target == NULL || si->target_x >= si->target_pitch || si->target_y >= si->target_height) {
        return 0;
    }
    width = handle->Width;
    if (width > si->target_pitch - si->target_x) {
        width = si->target_pitch - si->target_x;
    }
    row_count = handle->Height;
    if (row_count > si->target_height - si->target_y) {
        row_count = si->target_height - si->target_y;
    }
    for (row = 0; row < row_count; row++) {
        memcpy(si->target + (si->target_y + row) * si->target_pitch + si->target_x, src + row * handle->Width, width);
    }
    return 0;
}

void SMACK_STDCALL SmackNextFrame(HSMACK handle) {
    smack_internal* si;

    si = smack_internal_from_handle(handle);
    if (si != NULL && smk_next(si->smk_file) > 0) {
        si->frame_index++;
        smack_sync_frame(handle, si);
    }
}

unsigned int SMACK_STDCALL SmackWait(HSMACK handle) {
    smack_internal* si;
    Uint64 due;
    Uint64 now;

    si = smack_internal_from_handle(handle);
    if (si == NULL || !si->started) {
        return 0;
    }
    due = si->start_time + (Uint64)(si->frame_index * si->ns_per_frame);
    now = SDL_GetTicksNS();
    if (now >= due) {
        return 0;
    }
    return (unsigned int)((due - now) / SDL_NS_PER_MS) + 1;
}

int SMACK_STDCALL SmackGoto(HSMACK handle, long frame) {
    smack_internal* si;

    si = smack_internal_from_handle(handle);
    if (si == NULL) {
        return -1;
    }
    if (smk_seek_keyframe(si->smk_file, (unsigned long)frame) != 0) {
        return -1;
    }
    si->frame_index = (unsigned long)frame;
    smack_sync_frame(handle, si);
    return 0;
}

void SMACK_STDCALL SmackToBuffer(HSMACK handle, unsigned int uX, unsigned int uY, unsigned int uPitch, unsigned int uHeight, void* pBuffer, unsigned int uFlags) {
    smack_internal* si;

    (void)uFlags;
    si = smack_internal_from_handle(handle);
    if (si == NULL) {
        return;
    }
    si->target = pBuffer;
    si->target_x = uX;
    si->target_y = uY;
    si->target_pitch = uPitch;
    si->target_height = uHeight;
}

unsigned int SMACK_STDCALL SmackToBufferRect(HSMACK handle, unsigned int uSmackSurface) {
    (void)handle;
    (void)uSmackSurface;
    return 0;
}

HSMACKBLIT SMACK_STDCALL SmackBlitOpen(unsigned int uSurfaceFormat) {
    (void)uSurfaceFormat;
    return (HSMACKBLIT)1;
}

void SMACK_STDCALL SmackBlitSetPalette(HSMACKBLIT hBlit, void* pPalette, unsigned int uPalType) {
    (void)hBlit;
    (void)pPalette;
    (void)uPalType;
}

void SMACK_STDCALL SmackBlit(HSMACKBLIT hBlit, void* pDest, unsigned int uDestPitch, unsigned int uDestX, unsigned int uDestY, void* pSrc, unsigned int uSrcPitch, unsigned int uSrcX, unsigned int uSrcY, unsigned int uSrcZ, unsigned int uSrcW) {
    (void)hBlit;
    (void)pDest;
    (void)uDestPitch;
    (void)uDestX;
    (void)uDestY;
    (void)pSrc;
    (void)uSrcPitch;
    (void)uSrcX;
    (void)uSrcY;
    (void)uSrcZ;
    (void)uSrcW;
}

void SMACK_STDCALL SmackBlitClose(HSMACKBLIT hBlit) {
    (void)hBlit;
}

int SMACK_STDCALL SmackBlitClear(HSMACKBLIT a1, unsigned short* pFrameData, unsigned int uTargetSurfacePitch, unsigned int uOutX, unsigned int uOutY, unsigned int uOutZ, unsigned int uOutW, int a8) {
    (void)a1;
    (void)pFrameData;
    (void)uTargetSurfacePitch;
    (void)uOutX;
    (void)uOutY;
    (void)uOutZ;
    (void)uOutW;
    (void)a8;
    return 0;
}

int SMACK_STDCALL SmackBufferOpen(SMACK_HWND a1, long a2, long a3, long a4, long a5, long a6) {
    (void)a1;
    (void)a2;
    (void)a3;
    (void)a4;
    (void)a5;
    (void)a6;
    /* The game only checks for failure (NULL / 0). */
    return 1;
}

void SMACK_STDCALL SmackBufferClose(HSMACKBUF a1) {
    (void)a1;
}

void SMACK_STDCALL SmackBufferNewPalette(HSMACKBUF a1, void* a2, unsigned int a3) {
    (void)a1;
    (void)a2;
    (void)a3;
}

int SMACK_FASTCALL SmackVolumePan(HSMACK a3, long a4, long a5, long a6) {
    (void)a3;
    (void)a4;
    (void)a5;
    (void)a6;
    return 0;
}

unsigned int SMACK_STDCALL SmackSoundOnOff(HSMACK handle, unsigned int bOn) {
    smack_internal* si;

    si = smack_internal_from_handle(handle);
    if (si == NULL) {
        return 0;
    }
    if (si->sound != NULL) {
        SDL_SetAudioStreamGain(si->sound, bOn ? 1.f : 0.f);
    }
    return bOn;
}

void SMACK_STDCALL SmackColorRemapWithTrans(HSMACK a1, void* a2, unsigned int a3, unsigned int a4, unsigned int a5) {
    (void)a1;
    (void)a2;
    (void)a3;
    (void)a4;
    (void)a5;
}
