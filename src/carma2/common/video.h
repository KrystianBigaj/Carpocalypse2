#ifndef CARPOCALYPSE2_VIDEO_H
#define CARPOCALYPSE2_VIDEO_H

#include "c2_hooks.h"

#include "carpocalypse2_types.h"

#include <Movies.h>

extern int gRecording_paused;
extern tU32 gRecording_time;
extern int gRecording_mouse_disabled;
extern br_uint_16* gQuicktime_frame_pixels;
extern br_uint_16* gQuicktime_frame_pixel_conversion_table;
extern int gShow_status_message;
extern int gStatus_message_1;
extern int gStatus_message_2;
extern undefined4 gNext_replay_record_state;
extern short gQuicktime_movie_file;
struct FSSpec;
extern struct FSSpec gQt_file_spec;

undefined4 C2_HOOK_FASTCALL FUN_004e2100(void);

void C2_HOOK_CDECL InitQuickTimeStuff(void);

void C2_HOOK_FASTCALL KillStatusMessage(void);

void C2_HOOK_FASTCALL ShowStatusMessage(int msg1, int msg2);

void C2_HOOK_FASTCALL TidyMovieARDisplay(void);

void C2_HOOK_FASTCALL FreeOffQTshite(void);

int C2_HOOK_FASTCALL GetMovieWidth(void);

int C2_HOOK_FASTCALL GetMovieHeight(void);

OSErr C2_HOOK_FASTCALL InitMovie(void);

OSErr C2_HOOK_FASTCALL CreateMovie(void);

OSErr C2_HOOK_FASTCALL WriteBannerFrame(void);

void C2_HOOK_FASTCALL Convert565BrPixelmapTo555BigEndianPixmap(PixMapHandle pPixmap, br_pixelmap* pScreen);

OSErr C2_HOOK_FASTCALL GenerateOneMovieFrame(br_pixelmap* pScreen);

void C2_HOOK_FASTCALL TrapS3SoundOutput(void);

void C2_HOOK_FASTCALL FreeS3SoundOutput(void);

int C2_HOOK_FASTCALL MovieRecordFrame(br_pixelmap *pScreen, int pFrame_period);

int C2_HOOK_FASTCALL GetNextReplayRecordState(void);

extern int gShow_status_message;
extern int gStatus_message_1;
extern int gStatus_message_2;
extern undefined4 gNext_replay_record_state;

#endif //CARPOCALYPSE2_VIDEO_H
