#include "options.h"

#include "errors.h"
#include "globvars.h"

#include "drmem.h"

#include "flicplay.h"

#include "font.h"

#include "graphics.h"

#include "interface-graphics.h"

#include "intrface.h"

#include "network.h"

#include "displays.h"
#include "flicplay.h"
#include "grafdata.h"
#include "input.h"
#include "oppoproc.h"
#include "platform.h"
#include "sound.h"

extern void C2_HOOK_FASTCALL LoadKeyMapping(void);
extern void C2_HOOK_FASTCALL FUN_004b3ec0(void);
extern float gUNK_0058a6e0;

#include "loading.h"
#include "utility.h"

#include "brucetrk.h"

#include "depth.h"

#include "graphics1.h"

#include "sound.h"

#include "spark.h"

#include "world.h"

#include "c2_string.h"

#include "carpocalypse2_macros.h"
#include "carpocalypse2_types.h"
// (options.h contents inlined in the merged headers)
#include "loading1.h"
#include "packfile.h"
#include "globvars.h"
extern void C2_HOOK_FASTCALL LoadKeyMapping(void);
// GLOBAL: CARMA2_HW 0x006869e0
extern int gBackup_key_mappings[4][77];
extern int gKey_map_index;
extern int gKey_mapping[77];
extern int gOrig_key_map_index;

// GLOBAL: CARMA2_HW 0x00688458
char* gKey_names[153];

// GLOBAL: CARMA2_HW 0x006918d0
char* gOptions_key_names[153];

// GLOBAL: CARMA2_HW 0x00691798
int gOrig_key_mapping[77];

// GLOBAL: CARMA2_HW 0x0069178c
int gKey_count;

// GLOBAL: CARMA2_HW 0x00691b34
int gPending_entry;

// GLOBAL: CARMA2_HW 0x00691b38
int gCurrent_key;

extern int gLast_graph_sel__options;
extern tU8* gThe_interface_spec__options;

// GLOBAL: CARMA2_HW 0x0058a6e4
const br_scalar gFloat_0058a6e4 = 0.2f;

// GLOBAL: CARMA2_HW 0x0058a6e8
const br_scalar gFloat_0058a6e8 = 1.0f;

// GLOBAL: CARMA2_HW 0x0058a6ec
const br_scalar gFloat_0058a6ec = 0.5f;

// GLOBAL: CARMA2_HW 0x0058a6f0
const br_scalar gFloat_0058a6f0 = 0.25f;

// GLOBAL: CARMA2_HW 0x00688440
int gOrig_key_map_index;

// GLOBAL: CARMA2_HW 0x006869e0
int gBackup_key_mappings[4][77];


#include "errors.h"
#include "globvars.h"
#include "loading1.h"
#include "utility.h"

#include "c2_string.h"

#include "carpocalypse2_macros.h"
#include "carpocalypse2_types.h"


#ifdef CARPOCALYPSE2_MATCHING
#endif
#ifdef CARPOCALYPSE2_MATCHING
extern void C2_HOOK_CDECL BrMemFree();
#endif
#ifdef CARPOCALYPSE2_MATCHING
extern void* C2_HOOK_CDECL BrMemAllocate();
extern FILE* C2_HOOK_FASTCALL DRfopen(const char* pFilename, const char* pMode);
extern void C2_HOOK_FASTCALL DisposeFont(int pFont_ID);
extern int C2_HOOK_FASTCALL DoInterfaceScreen(const tInterface_spec* pSpec, int pOptions, int pCurrent_choice);
extern void C2_HOOK_FASTCALL FUN_004b4070(void);
extern void C2_HOOK_FASTCALL FadePaletteDown(void);
extern void C2_NORETURN C2_HOOK_CDECL FatalError();
extern int C2_HOOK_FASTCALL GetAccessoryRendering(void);
extern int C2_HOOK_FASTCALL GetCarSimplificationLevel(void);
extern tCar_texturing_level C2_HOOK_FASTCALL GetCarTexturingLevel(void);
extern int C2_HOOK_FASTCALL GetDepthCueingOn(void);
extern tRoad_texturing_level C2_HOOK_FASTCALL GetRoadTexturingLevel(void);
extern tShadow_level C2_HOOK_FASTCALL GetShadowLevel(void);
extern int C2_HOOK_FASTCALL GetSkyTextureOn(void);
extern int C2_HOOK_FASTCALL GetSmokeOn(void);
extern int C2_HOOK_FASTCALL GetSoundDetailLevel(void);
extern tWall_texturing_level C2_HOOK_FASTCALL GetWallTexturingLevel(void);
extern br_scalar C2_HOOK_STDCALL GetYon(void);
extern br_scalar C2_HOOK_STDCALL GetYonFactor(void);
extern void C2_HOOK_FASTCALL LoadFont(int pFont_ID);
extern void C2_HOOK_FASTCALL NetFullScreenMessage(int pStr_index, int pLeave_it_up_there);
extern int C2_HOOK_FASTCALL PDFileUnlock(const char* pThe_path);
extern int C2_HOOK_FASTCALL PFfclose(FILE* pFile);
extern char* C2_HOOK_FASTCALL PFfgets(char* buffer, br_size_t size, FILE* pFile);
extern void C2_HOOK_FASTCALL PathCat(char* pDestn_str, const char* pStr_1, const char* pStr_2);
extern void C2_HOOK_FASTCALL PreloadBunchOfFlics(int pBunch_index);
extern void C2_HOOK_FASTCALL PrintMemoryDump(int pFlags, char* pTitle);
extern void C2_HOOK_FASTCALL RunFlic(int pIndex);
extern void C2_HOOK_FASTCALL StripControls(char* pStr);
extern void C2_HOOK_FASTCALL UnlockBunchOfFlics(int pBunch_index);
extern void __cdecl _ftol();
extern tPath_name gApplication_path;
extern tFrontend_spec gFrontend_QUIT;
extern char gNext_crush_actor_id[];
extern char gPed_flags_0058f2e4[];
extern tProgram_state gProgram_state;
#endif
#ifdef CARPOCALYPSE2_MATCHING
extern int C2_HOOK_FASTCALL SaveOptions(void);
extern void C2_HOOK_FASTCALL SetAccessoryRendering(int pOn);
extern void C2_HOOK_FASTCALL SetCarSimplificationLevel(int pLevel);
extern void C2_HOOK_FASTCALL SetCarTexturingLevel(tCar_texturing_level pLevel);
extern void C2_HOOK_FASTCALL SetDepthCueingOn(int pOn);
extern void C2_HOOK_FASTCALL SetRoadTexturingLevel(tRoad_texturing_level pLevel);
extern void C2_HOOK_FASTCALL SetShadowLevel(tShadow_level pLevel);
extern void C2_HOOK_FASTCALL SetSkyTextureOn(int skyTextureOn);
extern void C2_HOOK_FASTCALL SetSmokeOn(int pSmoke_on);
extern void C2_HOOK_FASTCALL SetSoundDetailLevel(int pLevel);
extern void C2_HOOK_FASTCALL SetWallTexturingLevel(tWall_texturing_level pLevel);
extern void C2_HOOK_STDCALL SetYon(br_scalar pYon);
extern void C2_HOOK_STDCALL SetYonFactor(br_scalar pNew);
#endif
#ifdef CARPOCALYPSE2_MATCHING
extern char gFloat_0065ceec[];
extern char gFloat_0065cf04[];
#endif
#ifdef CARPOCALYPSE2_MATCHING
extern char gMatchFloat_0065ceec[];
extern char gMatchFloat_0065cf04[];
#endif
// GLOBAL: CARMA2_HW 0x0065bd30
static int gKey_defns[18] = {
    48, 49, 46, 47, 53, 44, 59, 57, 55,
    45, 50, 51, 52, 56, 62, 63, 64, 66,
};

// GLOBAL: CARMA2_HW 0x00691b3c
static int gKey_map_flic_shown;

// FUNCTION: CARMA2_HW 0x004b21a0
int C2_HOOK_FASTCALL SoundOptionsDone(int pCurrent_choice, int pCurrent_mode, int pGo_ahead, int pEscaped, int pTimed_out) {

    DrawDial(0, 4 * gProgram_state.music_volume, 0);
    DrawDial(1, 4 * gProgram_state.effects_volume, 0);
    return pCurrent_choice;
}

// FUNCTION: CARMA2_HW 0x004b21e0
int C2_HOOK_FASTCALL SoundOptionsLeft(int* pCurrent_choice, int* pCurrent_mode) {
    int* link;
    int old_volume;

    if (*pCurrent_choice != 2) {
        link = *pCurrent_choice == 0 ? &gProgram_state.music_volume : &gProgram_state.effects_volume;
        old_volume = *link;
        *link = old_volume - 1;
        if (*link < 0) {
            *link = 0;
        }
        SetSoundVolumes(0);
        DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
        DrawDial(*pCurrent_choice, 4 * old_volume, 4 * *link);
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x004b2240
int C2_HOOK_FASTCALL SoundOptionsRight(int* pCurrent_choice, int* pCurrent_mode) {
    int* link;
    int old_volume;

    if (*pCurrent_choice != 2) {
        link = *pCurrent_choice == 0 ? &gProgram_state.music_volume : &gProgram_state.effects_volume;
        old_volume = *link;
        *link = old_volume + 1;
        if (*link > 6) {
            *link = 6;
        }
        SetSoundVolumes(0);
        DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
        DrawDial(*pCurrent_choice, 4 * old_volume, 4 * *link);
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x004b22a0
int C2_HOOK_FASTCALL SoundClick(int* pCurrent_choice, int* pCurrent_mode, int pX_offset, int pY_offset) {
    float x;
    float y;
    float angle;
    int* link;
    int old_volume;

    x = (float)(pX_offset - gCurrent_graf_data->field_0x124);
    y = (float)(gCurrent_graf_data->field_0x128 - pY_offset);
    if (y > 0.f) {
        if (x != 0.f) {
            angle = (float)atan(y / x);
        } else {
            angle = 1.5707964f;
        }
        if (angle < 0.f) {
            angle -= -3.141592653589793;
        }
        /* The dial has no numbers in the last ten degrees at both ends. */
        if (angle > 0.17453292519943295 && angle < 2.9670597283903604) {
            link = *pCurrent_choice == 0 ? &gProgram_state.music_volume : &gProgram_state.effects_volume;
            old_volume = *link;
            *link = (int)((0.23300145514124296 - (angle - 2.9670597283903604)) * 2.1459093450592635);
            if (*link > 6) {
                *link = 6;
            } else if (*link < 0) {
                *link = 0;
            }
            if (*link != old_volume) {
                SetSoundVolumes(0);
                /* The original asks for the direction, but both have the same sound. */
                if (*link > old_volume) {
                    DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
                } else {
                    DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
                }
                DrawDial(*pCurrent_choice, 4 * old_volume, 4 * *link);
            }
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x004b23d0
void C2_HOOK_FASTCALL DrawInitialRadios(void) {
    int i;

    RemoveTransientBitmaps(1);
    DontLetFlicFuckWithPalettes();
    TurnFlicTransparencyOn();
    for (i = 0; i < 12; i++) {
        RunFlicAt(0x120, gDial_flic_options[i].flic_frames[gDial_flic_options[i].selected], gDial_flic_options[i].y);
    }
    TurnFlicTransparencyOff();
    LetFlicFuckWithPalettes();
}

// FUNCTION: CARMA2_HW 0x004b2600
int C2_HOOK_FASTCALL GraphOptDown(int* pCurrent_choice, int* pCurrent_mode) {

    if (*pCurrent_mode == 0) {
        *pCurrent_mode = 1;
        *pCurrent_choice = 2;
    } else if (*pCurrent_choice == 14) {
        *pCurrent_mode = 0;
        *pCurrent_choice = 0;
    } else {
        return 0;
    }
    DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
    return 1;
}

static void SetKeysToDefault(void) {
    tPath_name the_path;
    FILE* f;
    int i;

    PathCat(the_path, gApplication_path, "DKEYMAPX.TXT");
    the_path[strlen(the_path) - 5] = '0' + gKey_map_index;
    f = DRfopen(the_path, "rt");
    if (f == NULL) {
        FatalError(9);
    }
    for (i = 0; i < (int)CARPOCALYPSE2_ASIZE(gKey_mapping); i++) {
        fscanf(f, "%d", &gKey_mapping[i]);
    }
    PFfclose(f);
}

static void SaveKeyMapping__options(void) {
    tPath_name the_path;
    FILE* f;
    int i;

    PathCat(the_path, gApplication_path, "KEYMAP_X.TXT");
    the_path[strlen(the_path) - 5] = '0' + gKey_map_index;
    PDFileUnlock(the_path);
    f = DRfopen(the_path, "wb");
    if (f == NULL) {
        FatalError(9);
    }
    for (i = 0; i < (int)CARPOCALYPSE2_ASIZE(gKey_mapping); i++) {
        fprintf(f, "%d", gKey_mapping[i]);
        fputc('\r', f);
        fputc('\n', f);
    }
    PFfclose(f);
}

static void ChangeKeyMapIndex__options(int pNew_index) {
    int old_index;

    SaveKeyMapping__options();
    gKey_map_index = pNew_index;
    LoadKeyMapping();
    memcpy(gOrig_key_mapping, gKey_mapping, sizeof(gKey_mapping));

    old_index = gDial_flic_options[12].selected;
    RemoveTransientBitmaps(1);
    DontLetFlicFuckWithPalettes();
    TurnFlicTransparencyOn();
    RunFlicAt(0x11f, gDial_flic_options[12].flic_frames[old_index], gDial_flic_options[12].y);
    TurnFlicTransparencyOff();
    LetFlicFuckWithPalettes();
    RemoveTransientBitmaps(1);
    DontLetFlicFuckWithPalettes();
    TurnFlicTransparencyOn();
    RunFlicAt(0x120, gDial_flic_options[12].flic_frames[pNew_index], gDial_flic_options[12].y);
    TurnFlicTransparencyOff();
    LetFlicFuckWithPalettes();
    gDial_flic_options[12].selected = pNew_index;
}

/* The place of a key in the list, or of the choice of the key map for -1 */
// FUNCTION: CARMA2_HW 0x004b2c30
void C2_HOOK_FASTCALL GetKeyCoords(int pIndex, int* pY, int* pName_x, int* pKey_x, int* pEnd_box) {
    int col;

    if (pIndex < 0) {
        *pName_x = gCurrent_graf_data->field_0x3c4;
        *pKey_x = 0;
        *pEnd_box = 2 * gCurrent_graf_data->field_0x3cc - gCurrent_graf_data->field_0x3c4 - 7;
        *pY = gCurrent_graf_data->field_0x3dc;
        return;
    }
    col = pIndex >= (gKey_count + 1) / 2;
    *pY = gCurrent_graf_data->field_0x3d8 + gCurrent_graf_data->field_0x3d4 * (pIndex % ((gKey_count + 1) / 2));
    if (col) {
        *pName_x = gCurrent_graf_data->field_0x3cc;
        *pKey_x = gCurrent_graf_data->field_0x3d0;
        *pEnd_box = 2 * gCurrent_graf_data->field_0x3cc - gCurrent_graf_data->field_0x3c4 - 7;
    } else {
        *pName_x = gCurrent_graf_data->field_0x3c4;
        *pKey_x = gCurrent_graf_data->field_0x3c8;
        *pEnd_box = gCurrent_graf_data->field_0x3cc - 7;
    }
}

// FUNCTION: CARMA2_HW 0x004b28c0
void C2_HOOK_FASTCALL DrawKeyAssignments(int pCurrent_choice, int pCurrent_mode) {
    int i;
    int mouse_x;
    int mouse_y;
    int y;
    int name_x;
    int key_x;
    int end_box;
    int new_key;
    tDR_font* name_font;
    tDR_font* key_font;

    if (gMouse_in_use && pCurrent_choice == 4) {
        GetMousePosition(&mouse_x, &mouse_y);
        if (mouse_y >= gCurrent_graf_data->field_0x3dc
                && mouse_y <= gCurrent_graf_data->field_0x3dc + gFonts[12].height + 5
                && mouse_x > gCurrent_graf_data->field_0x3c4
                && mouse_x < 2 * gCurrent_graf_data->field_0x3cc - gCurrent_graf_data->field_0x3c4 - 7) {
            gCurrent_key = -1;
        } else {
            new_key = mouse_x > gCurrent_graf_data->field_0x3cc ? (gKey_count + 1) / 2 : 0;
            if (mouse_y >= gCurrent_graf_data->field_0x3d8 - 2
                    && mouse_y < gCurrent_graf_data->field_0x3d8 + gCurrent_graf_data->field_0x3d4 * (gKey_count + 1) / 2) {
                new_key += (mouse_y - gCurrent_graf_data->field_0x3d8 - 2) / gCurrent_graf_data->field_0x3d4;
                if (new_key >= 0 && new_key < gKey_count) {
                    gCurrent_key = new_key;
                }
            }
        }
    }
    BrPixelmapRectangleFill(gBack_screen,
        gCurrent_graf_data->field_0x3c4 - 3,
        gCurrent_graf_data->field_0x3d8 - 3,
        2 * (gCurrent_graf_data->field_0x3cc - gCurrent_graf_data->field_0x3c4) - 3,
        gCurrent_graf_data->field_0x3d4 * gKey_count / 2 + 4,
        0);
    GetKeyCoords(-1, &y, &name_x, &key_x, &end_box);
    DrawRectangleOutline(gBack_screen, name_x - 3, y - 3, end_box, y + gFonts[12].height + 2, 0);
    for (i = 0; i < gKey_count; i++) {
        GetKeyCoords(i, &y, &name_x, &key_x, &end_box);
        if (gCurrent_key == i && pCurrent_mode != 0) {
            name_font = &gFonts[10];
            key_font = &gFonts[12];
        } else {
            name_font = &gFonts[9];
            key_font = &gFonts[11];
        }
        DRPixelmapText(gBack_screen, name_x, y, name_font, GetMiscString(140 + i), 640);
        DRPixelmapText(gBack_screen, key_x, y, key_font, gOptions_key_names[gKey_mapping[gKey_defns[i]] + 2], 640);
        if (gCurrent_key == i && pCurrent_mode != 0) {
            DrawRectangleOutline(gBack_screen, name_x - 3, y - 3, end_box, y + key_font->height + 2, 0x2d);
        }
    }
    if (gCurrent_key < 0 && pCurrent_mode != 0) {
        GetKeyCoords(-1, &y, &name_x, &key_x, &end_box);
        DrawRectangleOutline(gBack_screen, name_x - 3, y - 3, end_box, y + key_font->height + 2, 0x2d);
    }
    if (gKey_map_flic_shown && (pCurrent_mode == 0 || gCurrent_key >= 0)) {
        DontLetFlicFuckWithPalettes();
        TurnFlicTransparencyOn();
        RunFlicAt(0xc1, gCurrent_graf_data->field_0x3e0, gCurrent_graf_data->field_0x3e4);
        TurnFlicTransparencyOff();
        LetFlicFuckWithPalettes();
    } else if (!gKey_map_flic_shown && pCurrent_mode != 0 && gCurrent_key < 0) {
        DontLetFlicFuckWithPalettes();
        TurnFlicTransparencyOn();
        RunFlicAt(0xc2, gCurrent_graf_data->field_0x3e0, gCurrent_graf_data->field_0x3e4);
        TurnFlicTransparencyOff();
        LetFlicFuckWithPalettes();
    }
    gKey_map_flic_shown = pCurrent_mode != 0 && gCurrent_key < 0;
}

// FUNCTION: CARMA2_HW 0x004b2d50
int C2_HOOK_FASTCALL KeyAssignLeft(int* pCurrent_choice, int* pCurrent_mode) {
    int new_index;

    if (gCurrent_key < 0) {
        new_index = gKey_map_index == 0 ? 3 : gKey_map_index - 1;
        ChangeKeyMapIndex__options(new_index);
        DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
        return 1;
    }
    if (gCurrent_key < (gKey_count + 1) / 2) {
        gCurrent_key += (gKey_count + 1) / 2;
        if (gCurrent_key >= gKey_count) {
            gCurrent_key -= (gKey_count + 1) / 2;
        }
    } else {
        gCurrent_key -= (gKey_count + 1) / 2;
    }
    DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
    return 1;
}

// FUNCTION: CARMA2_HW 0x004b2f10
int C2_HOOK_FASTCALL KeyAssignRight(int* pCurrent_choice, int* pCurrent_mode) {
    int new_index;

    if (gCurrent_key < 0) {
        new_index = gKey_map_index >= 3 ? 0 : gKey_map_index + 1;
        ChangeKeyMapIndex__options(new_index);
        DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
        return 1;
    }
    if (gCurrent_key < (gKey_count + 1) / 2) {
        gCurrent_key += (gKey_count + 1) / 2;
        if (gCurrent_key >= gKey_count) {
            gCurrent_key -= (gKey_count + 1) / 2;
        }
    } else {
        gCurrent_key -= (gKey_count + 1) / 2;
    }
    DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
    return 1;
}

// FUNCTION: CARMA2_HW 0x004b30d0
int C2_HOOK_FASTCALL KeyAssignUp(int* pCurrent_choice, int* pCurrent_mode) {

    if (*pCurrent_mode == 0) {
        gCurrent_key = -1;
        *pCurrent_choice = 4;
        *pCurrent_mode = 1;
        DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
    } else if (gCurrent_key < 0) {
        gCurrent_key = (gKey_count + 1) / 2 - 1;
        *pCurrent_choice = 4;
        *pCurrent_mode = 1;
        DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
    } else if (gCurrent_key > (gKey_count + 1) / 2) {
        gCurrent_key--;
    } else if (gCurrent_key == (gKey_count + 1) / 2 || gCurrent_key == 0) {
        *pCurrent_choice = 0;
        *pCurrent_mode = 0;
    } else {
        gCurrent_key--;
    }
    DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
    return 1;
}

// FUNCTION: CARMA2_HW 0x004b3170
int C2_HOOK_FASTCALL KeyAssignDown(int* pCurrent_choice, int* pCurrent_mode) {

    if (*pCurrent_mode == 0) {
        if (*pCurrent_choice < 2) {
            gCurrent_key = 0;
            *pCurrent_choice = 4;
            *pCurrent_mode = 1;
        } else {
            gCurrent_key = (gKey_count + 1) / 2;
            *pCurrent_choice = 4;
            *pCurrent_mode = 1;
        }
    } else if (gCurrent_key < 0) {
        *pCurrent_choice = 0;
        *pCurrent_mode = 0;
    } else if (gCurrent_key >= (gKey_count + 1) / 2) {
        if (gCurrent_key < gKey_count - 1) {
            gCurrent_key++;
        } else {
            gCurrent_key = -1;
        }
    } else if (gCurrent_key < (gKey_count + 1) / 2 - 1) {
        gCurrent_key++;
    } else {
        gCurrent_key = -1;
    }
    DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
    return 1;
}

// FUNCTION: CARMA2_HW 0x004b3220
int C2_HOOK_FASTCALL KeyAssignGoAhead(int* pCurrent_choice, int* pCurrent_mode) {
    int key;
    int i;
    int j;
    int y;
    int name_x;
    int key_x;
    int end_box;
    int unassigned;

    RemoveTransientBitmaps(1);
    if (*pCurrent_mode != 0) {
        if (gCurrent_key < 0) {
            ChangeKeyMapIndex__options(gKey_map_index >= 3 ? 0 : gKey_map_index + 1);
            return 0;
        }
        PDScreenBufferSwap(0);
        CyclePollKeys();
        PollKeys();
        WaitForNoKeys();
        GetKeyCoords(gCurrent_key, &y, &name_x, &key_x, &end_box);
        gPending_entry = -1;
        do {
            key = PDAnyKeyDown();
            if (key != -1 && key != 0x3f) {
                for (i = 28; i <= 76; i++) {
                    if (gKey_mapping[i] == key && i != gKey_defns[gCurrent_key]) {
                        /* The key belongs to something else. Take it away, unless that is not in the list. */
                        for (j = 0; j < CARPOCALYPSE2_ASIZE(gKey_defns); j++) {
                            if (gKey_defns[j] == i) {
                                gKey_mapping[i] = -2;
                                gPending_entry = j;
                                break;
                            }
                        }
                        if (gPending_entry < 0) {
                            DRS3StartSound(gEffects_outlet, 3100);
                            key = -1;
                            break;
                        }
                    }
                }
            }
            CyclePollKeys();
            PollKeys();
            if ((int)PDGetTotalTime() / 100 & 1) {
                DRPixelmapText(gBack_screen, key_x, y, &gFonts[12],
                    gOptions_key_names[gKey_mapping[gKey_defns[gCurrent_key]] + 2], 640);
            } else {
                BrPixelmapRectangleFill(gBack_screen, key_x, y, end_box - key_x, gFonts[12].height, 0);
            }
            PDScreenBufferSwap(0);
        } while (key == -1 && !EitherMouseButtonDown());
        DRS3StartSound(gEffects_outlet, 3004);
        WaitForNoKeys();
        if (key != 0x3f && key != -1) {
            gKey_mapping[gKey_defns[gCurrent_key]] = key;
        }
        if (gPending_entry >= 0) {
            *pCurrent_choice = gPending_entry + 4;
            gCurrent_key = gPending_entry;
        }
        return 0;
    }

    unassigned = -1;
    if (*pCurrent_choice == 0) {
        for (i = 0; i < CARPOCALYPSE2_ASIZE(gKey_defns); i++) {
            if (gKey_mapping[gKey_defns[i]] == -2) {
                unassigned = i;
                break;
            }
        }
    }
    if (unassigned < 0) {
        DontLetFlicFuckWithPalettes();
        TurnFlicTransparencyOn();
        RunFlicAt(((tInterface_spec*)gThe_interface_spec__options)->pushed_flics[*pCurrent_choice].flic_index,
            ((tInterface_spec*)gThe_interface_spec__options)->pushed_flics[*pCurrent_choice].x[gReal_graf_data_index],
            ((tInterface_spec*)gThe_interface_spec__options)->pushed_flics[*pCurrent_choice].y[gReal_graf_data_index]);
        TurnFlicTransparencyOff();
        LetFlicFuckWithPalettes();
    }
    switch (*pCurrent_choice) {
    case 0:
        if (unassigned >= 0) {
            *pCurrent_choice = unassigned + 4;
            *pCurrent_mode = 1;
            gCurrent_key = unassigned;
            gMouse_in_use = 0;
            DRS3StartSound(gEffects_outlet, 3100);
            return 0;
        }
        return 1;
    case 1:
        *pCurrent_choice = -1;
        return 1;
    case 2:
        SetKeysToDefault();
        return 0;
    case 3:
        return 1;
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x004b36f0
int C2_HOOK_FASTCALL KeyAssignClick(int* pCurrent_choice, int* pCurrent_mode, int pX_offset, int pY_offset) {
    int x;
    int y;
    int i;

    if (gCurrent_key < 0) {
        GetMousePosition(&x, &y);
        for (i = gDial_flic_options[12].count - 1; i >= 0; i--) {
            if (x + 3 >= gDial_flic_options[12].flic_frames[i]) {
                DRS3StartSound(gEffects_outlet, eSoundId_LeftButton);
                ChangeKeyMapIndex__options(i);
                return 0;
            }
        }
    } else {
        KeyAssignGoAhead(pCurrent_choice, pCurrent_mode);
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x004b38b0
void C2_HOOK_FASTCALL DrawInitialKMRadios(void) {
    int index;

    RemoveTransientBitmaps(1);
    DontLetFlicFuckWithPalettes();
    TurnFlicTransparencyOn();
    index = gKey_map_index;
    RunFlicAt(0x120, gDial_flic_options[12].flic_frames[index], gDial_flic_options[12].y);
    gDial_flic_options[12].selected = gKey_map_index;
    TurnFlicTransparencyOff();
    LetFlicFuckWithPalettes();
}

// FUNCTION: CARMA2_HW 0x004b3900
void C2_HOOK_FASTCALL LoadSoundOptionsData(void) {

    gDials_pix = LoadPixelmap("DIALSTCK.PIX");
    if (gDials_pix == NULL) {
        FatalError(42);
    }
}

// FUNCTION: CARMA2_HW 0x004b3920
void C2_HOOK_FASTCALL FreeSoundOptionsData(void) {

    BrPixelmapFree(gDials_pix);
}

// FUNCTION: CARMA2_HW 0x004b3930
void C2_HOOK_FASTCALL DrawDisabledOptions(void) {
    br_pixelmap* image;

    PrintMemoryDump(0, "INSIDE OPTIONS");
    image = LoadPixelmap("NOSNDOPT.PIX");
    DisableChoice(0);
    if (image != NULL) {
        DRPixelmapRectangleMaskedCopy(gBack_screen, gCurrent_graf_data->field_0x4a8, gCurrent_graf_data->field_0x4ac,
            image, 0, 0, image->width, image->height);
        BrPixelmapFree(image);
    }
    if (gProgram_state.track_spec.the_actor != NULL) {
        image = LoadPixelmap("NODETOPT.PIX");
        DisableChoice(1);
        if (image != NULL) {
            DRPixelmapRectangleMaskedCopy(gBack_screen, gCurrent_graf_data->field_0x4a0, gCurrent_graf_data->field_0x4a4,
                image, 0, 0, image->width, image->height);
            BrPixelmapFree(image);
        }
    }
}

/* The first screen */
// GLOBAL: CARMA2_HW 0x0065cbc0
static tFlicette gOptions_flicker_on[4] = {
    { 43, { 57, 114 }, { 41, 98 } },
    { 43, { 57, 114 }, { 78, 187 } },
    { 43, { 57, 114 }, { 114, 274 } },
    { 43, { 57, 114 }, { 154, 370 } },
};

// GLOBAL: CARMA2_HW 0x0065cc10
static tFlicette gOptions_flicker_off[4] = {
    { 42, { 57, 114 }, { 41, 98 } },
    { 42, { 57, 114 }, { 78, 187 } },
    { 42, { 57, 114 }, { 114, 274 } },
    { 42, { 57, 114 }, { 154, 370 } },
};

// GLOBAL: CARMA2_HW 0x0065cc60
static tFlicette gOptions_flicker_pushed[4] = {
    { 144, { 57, 114 }, { 41, 98 } },
    { 146, { 57, 114 }, { 78, 187 } },
    { 145, { 57, 114 }, { 114, 274 } },
    { 45, { 57, 114 }, { 154, 370 } },
};

// GLOBAL: CARMA2_HW 0x0065ccb0
static tMouse_area gOptions_mouse_areas[4] = {
    { { 57, 114 }, { 41, 98 }, { 123, 246 }, { 62, 149 }, 0, 0, 0, NULL },
    { { 57, 114 }, { 78, 187 }, { 123, 246 }, { 99, 238 }, 1, 0, 0, NULL },
    { { 57, 114 }, { 114, 274 }, { 123, 246 }, { 135, 324 }, 2, 0, 0, NULL },
    { { 57, 114 }, { 154, 370 }, { 123, 246 }, { 175, 420 }, 3, 0, 0, NULL },
};

// GLOBAL: CARMA2_HW 0x0065cd70
tInterface_spec gInterface_0065cd70 = {
    0,
    140,
    0,
    141,
    141,
    141,
    1,
    { -1, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { NULL, NULL },
    { -1, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { NULL, NULL },
    { -1, 0 },
    { -1, 0 },
    { 0, 0 },
    { 3, 0 },
    { NULL, NULL },
    { -1, 0 },
    { 1, 0 },
    { 0, 0 },
    { 3, 0 },
    { NULL, NULL },
    { 1, 1 },
    { NULL, NULL },
    { 1, 1 },
    { NULL, NULL },
    NULL,
    NULL,
    0,
    NULL,
    DrawDisabledOptions,
    NULL,
    0,
    { 0, 0 },
    NULL,
    3,
    1,
    4,
    gOptions_flicker_on,
    gOptions_flicker_off,
    gOptions_flicker_pushed,
    4,
    gOptions_mouse_areas,
    0,
    NULL,
};

/* The volumes */
// GLOBAL: CARMA2_HW 0x0065bf18
static tFlicette gSoundOptions_flicker_on[3] = {
    { 156, { 26, 52 }, { 21, 50 } },
    { 156, { 155, 310 }, { 88, 211 } },
    { 43, { 38, 76 }, { 153, 367 } },
};

// GLOBAL: CARMA2_HW 0x0065bf58
static tFlicette gSoundOptions_flicker_off[3] = {
    { 155, { 26, 52 }, { 21, 50 } },
    { 155, { 155, 310 }, { 88, 211 } },
    { 42, { 38, 76 }, { 153, 367 } },
};

// GLOBAL: CARMA2_HW 0x0065bf98
static tFlicette gSoundOptions_flicker_pushed[3] = {
    { 156, { 26, 52 }, { 21, 50 } },
    { 156, { 155, 310 }, { 88, 211 } },
    { 43, { 38, 76 }, { 153, 367 } },
};

// GLOBAL: CARMA2_HW 0x0065bfd8
static tMouse_area gSoundOptions_mouse_areas[3] = {
    { { 26, 52 }, { 21, 50 }, { 144, 288 }, { 97, 233 }, 0, 0, 0, SoundClick },
    { { 155, 310 }, { 88, 211 }, { 273, 546 }, { 164, 394 }, 1, 0, 0, SoundClick },
    { { 38, 76 }, { 153, 367 }, { 101, 202 }, { 173, 415 }, 2, 0, 0, NULL },
};

// GLOBAL: CARMA2_HW 0x0065c068
tInterface_spec gInterface_0065c068 = {
    0,
    150,
    0,
    0,
    0,
    0,
    1,
    { -1, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { SoundOptionsLeft, NULL },
    { -1, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { SoundOptionsRight, NULL },
    { -1, 0 },
    { -1, 0 },
    { 0, 0 },
    { 2, 0 },
    { NULL, NULL },
    { -1, 0 },
    { 1, 0 },
    { 0, 0 },
    { 2, 0 },
    { NULL, NULL },
    { 1, 1 },
    { NULL, NULL },
    { 1, 1 },
    { NULL, NULL },
    NULL,
    NULL,
    0,
    NULL,
    FUN_004b1ca0,
    SoundOptionsDone,
    0,
    { 0, 0 },
    NULL,
    2,
    1,
    3,
    gSoundOptions_flicker_on,
    gSoundOptions_flicker_off,
    gSoundOptions_flicker_pushed,
    3,
    gSoundOptions_mouse_areas,
    0,
    NULL,
};

/* The level of detail */
// GLOBAL: CARMA2_HW 0x0065c198
static tFlicette gGraphicsOptions_flicker_on[14] = {
    { 43, { 45, 90 }, { 166, 398 } },
    { 43, { 220, 440 }, { 166, 398 } },
    { 238, { 49, 98 }, { 36, 86 } },
    { 239, { 49, 98 }, { 45, 108 } },
    { 240, { 49, 98 }, { 54, 130 } },
    { 241, { 49, 98 }, { 67, 161 } },
    { 242, { 49, 98 }, { 76, 182 } },
    { 243, { 49, 98 }, { 89, 214 } },
    { 244, { 49, 98 }, { 98, 235 } },
    { 245, { 49, 98 }, { 111, 266 } },
    { 246, { 49, 98 }, { 120, 288 } },
    { 247, { 49, 98 }, { 129, 310 } },
    { 248, { 49, 98 }, { 138, 331 } },
    { 249, { 49, 98 }, { 150, 360 } },
};

// GLOBAL: CARMA2_HW 0x0065c2b0
static tFlicette gGraphicsOptions_flicker_off[14] = {
    { 42, { 45, 90 }, { 166, 398 } },
    { 42, { 220, 440 }, { 166, 398 } },
    { 265, { 49, 98 }, { 36, 86 } },
    { 266, { 49, 98 }, { 45, 108 } },
    { 267, { 49, 98 }, { 54, 130 } },
    { 268, { 49, 98 }, { 67, 161 } },
    { 269, { 49, 98 }, { 76, 182 } },
    { 270, { 49, 98 }, { 89, 214 } },
    { 271, { 49, 98 }, { 98, 235 } },
    { 272, { 49, 98 }, { 111, 266 } },
    { 273, { 49, 98 }, { 120, 288 } },
    { 274, { 49, 98 }, { 129, 310 } },
    { 275, { 49, 98 }, { 138, 331 } },
    { 276, { 49, 98 }, { 150, 360 } },
};

// GLOBAL: CARMA2_HW 0x0065c3c8
static tFlicette gGraphicsOptions_flicker_pushed[14] = {
    { 154, { 45, 90 }, { 166, 398 } },
    { 45, { 220, 440 }, { 166, 398 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
    { 45, { 210, 440 }, { 170, 408 } },
};

// GLOBAL: CARMA2_HW 0x0065c4e0
static tMouse_area gGraphicsOptions_mouse_areas[14] = {
    { { 45, 90 }, { 165, 396 }, { 107, 214 }, { 185, 444 }, 0, 0, 0, NULL },
    { { 220, 440 }, { 165, 396 }, { 276, 552 }, { 185, 444 }, 1, 0, 0, NULL },
    { { 49, 98 }, { 35, 84 }, { 284, 568 }, { 43, 103 }, 2, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 44, 106 }, { 284, 568 }, { 52, 125 }, 3, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 53, 127 }, { 284, 568 }, { 61, 146 }, 4, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 66, 158 }, { 284, 568 }, { 74, 178 }, 5, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 75, 180 }, { 284, 568 }, { 83, 199 }, 6, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 88, 192 }, { 284, 568 }, { 96, 230 }, 7, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 97, 233 }, { 284, 568 }, { 105, 252 }, 8, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 110, 264 }, { 284, 568 }, { 118, 283 }, 9, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 119, 286 }, { 284, 568 }, { 127, 305 }, 10, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 128, 307 }, { 284, 322 }, { 136, 326 }, 11, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 137, 329 }, { 284, 322 }, { 145, 348 }, 12, 1, 0, (void*)FUN_004b2640 },
    { { 49, 98 }, { 149, 358 }, { 284, 322 }, { 157, 377 }, 13, 1, 0, (void*)FUN_004b2640 },
};

// GLOBAL: CARMA2_HW 0x0065c780
tInterface_spec gInterface_0065c780 = {
    0,
    160,
    0,
    0,
    0,
    0,
    1,
    { -1, 0 },
    { -1, 0 },
    { 0, 2 },
    { 1, 13 },
    { NULL, (void*)FUN_004b2430 },
    { -1, 0 },
    { 1, 0 },
    { 0, 2 },
    { 1, 13 },
    { NULL, (void*)FUN_004b24f0 },
    { -1, -1 },
    { 0, -1 },
    { 0, 1 },
    { 0, 13 },
    { FUN_004b25c0, FUN_004b25c0 },
    { -1, -1 },
    { 1, 1 },
    { 0, 2 },
    { 0, 14 },
    { GraphOptDown, GraphOptDown },
    { 1, 1 },
    { NULL, (void*)FUN_004b2740 },
    { 1, 1 },
    { NULL, NULL },
    NULL,
    (void*)FUN_004b2800,
    0,
    NULL,
    DrawInitialRadios,
    NULL,
    0,
    { 0, 0 },
    NULL,
    1,
    1,
    14,
    gGraphicsOptions_flicker_on,
    gGraphicsOptions_flicker_off,
    gGraphicsOptions_flicker_pushed,
    14,
    gGraphicsOptions_mouse_areas,
    0,
    NULL,
};

/* The keys */
// GLOBAL: CARMA2_HW 0x0065c8b0
static tFlicette gControlOptions_flicker_on[4] = {
    { 177, { 51, 102 }, { 166, 398 } },
    { 177, { 112, 224 }, { 166, 398 } },
    { 177, { 173, 346 }, { 166, 398 } },
    { 177, { 234, 468 }, { 166, 398 } },
};

// GLOBAL: CARMA2_HW 0x0065c900
static tFlicette gControlOptions_flicker_off[4] = {
    { 176, { 51, 102 }, { 166, 398 } },
    { 176, { 112, 224 }, { 166, 398 } },
    { 176, { 173, 346 }, { 166, 398 } },
    { 176, { 234, 468 }, { 166, 398 } },
};

// GLOBAL: CARMA2_HW 0x0065c950
static tFlicette gControlOptions_flicker_pushed[4] = {
    { 172, { 51, 102 }, { 166, 398 } },
    { 175, { 112, 224 }, { 166, 398 } },
    { 174, { 173, 346 }, { 166, 398 } },
    { 173, { 234, 468 }, { 166, 398 } },
};

// GLOBAL: CARMA2_HW 0x0065c9a0
static tMouse_area gControlOptions_mouse_areas[5] = {
    { { 51, 102 }, { 166, 398 }, { 102, 204 }, { 187, 449 }, 0, 0, 0, NULL },
    { { 112, 224 }, { 166, 398 }, { 164, 328 }, { 187, 449 }, 1, 0, 0, NULL },
    { { 173, 346 }, { 166, 398 }, { 225, 450 }, { 187, 449 }, 2, 0, 0, NULL },
    { { 234, 468 }, { 166, 398 }, { 286, 572 }, { 187, 449 }, 3, 0, 0, NULL },
    { { 45, 90 }, { 33, 79 }, { 285, 570 }, { 159, 382 }, 4, 1, 0, KeyAssignClick },
};

// GLOBAL: CARMA2_HW 0x0065ca90
tInterface_spec gInterface_0065ca90 = {
    0,
    170,
    179,
    0,
    0,
    0,
    1,
    { -1, -1 },
    { -1, 0 },
    { 0, 4 },
    { 3, 4 },
    { NULL, KeyAssignLeft },
    { -1, -1 },
    { 1, 0 },
    { 0, 4 },
    { 3, 4 },
    { NULL, KeyAssignRight },
    { -1, -1 },
    { 0, 0 },
    { 0, 4 },
    { 3, 4 },
    { KeyAssignUp, KeyAssignUp },
    { -1, -1 },
    { 0, 0 },
    { 0, 4 },
    { 3, 4 },
    { KeyAssignDown, KeyAssignDown },
    { 1, 1 },
    { KeyAssignGoAhead, KeyAssignGoAhead },
    { 1, 1 },
    { NULL, NULL },
    NULL,
    DrawKeyAssignments,
    0,
    NULL,
    DrawInitialKMRadios,
    NULL,
    0,
    { 0, 0 },
    NULL,
    3,
    1,
    4,
    gControlOptions_flicker_on,
    gControlOptions_flicker_off,
    gControlOptions_flicker_pushed,
    5,
    gControlOptions_mouse_areas,
    0,
    NULL,
};

#ifndef CARPOCALYPSE2_MATCHING
static void DoSoundOptions(void) {

    DoInterfaceScreen(&gInterface_0065c068, 0, 0);
    if (gProgram_state.racing) {
        FadePaletteDown();
    } else {
        RunFlic(0x97);
    }
}

static void DoGraphicsOptions(void) {
    int level;
    float yon_factor;

    gThe_interface_spec__options = (tU8*)&gInterface_0065c780;
    gLast_graph_sel__options = -1;
    LoadFont(12);

    level = GetCarSimplificationLevel();
    gDial_flic_options[0].selected = level >= 2 ? level - 1 : level;
    switch (GetCarTexturingLevel()) {
    case 0: gDial_flic_options[1].selected = 2; break;
    case 1: gDial_flic_options[1].selected = 1; break;
    case 2: gDial_flic_options[1].selected = 0; break;
    default: break;
    }
    switch (GetShadowLevel()) {
    case 0: gDial_flic_options[2].selected = 2; break;
    case 1: gDial_flic_options[2].selected = 1; break;
    default: gDial_flic_options[2].selected = 0; break;
    }
    switch (GetWallTexturingLevel()) {
    case 0: gDial_flic_options[3].selected = 2; break;
    case 1: gDial_flic_options[3].selected = 1; break;
    case 2: gDial_flic_options[3].selected = 0; break;
    default: break;
    }
    switch (GetRoadTexturingLevel()) {
    case 0: gDial_flic_options[4].selected = 2; break;
    case 1: gDial_flic_options[4].selected = 0; break;
    default: break;
    }
    gDial_flic_options[5].selected = (int)((gUNK_0058a6e0 - GetYon()) * gFloat_0058a6e4);
    if (gDial_flic_options[5].selected > 3) {
        gDial_flic_options[5].selected = 3;
    }
    yon_factor = GetYonFactor();
    if (yon_factor >= 1.f) {
        gDial_flic_options[6].selected = 0;
    } else if (yon_factor >= .5f) {
        gDial_flic_options[6].selected = 1;
    } else if (yon_factor >= gFloat_0058a6f0) {
        gDial_flic_options[6].selected = 2;
    } else {
        gDial_flic_options[6].selected = 3;
    }
    gDial_flic_options[7].selected = !GetSkyTextureOn();
    gDial_flic_options[8].selected = !GetDepthCueingOn();
    gDial_flic_options[9].selected = !GetAccessoryRendering();
    gDial_flic_options[10].selected = !GetSmokeOn();
    gDial_flic_options[11].selected = 2 - GetSoundDetailLevel();

    if (DoInterfaceScreen(&gInterface_0065c780, 0, 0) == 0) {
        FUN_004b3ec0();
    }
    if (gProgram_state.racing) {
        FadePaletteDown();
    } else {
        RunFlic(0xa1);
    }
    DisposeFont(12);
}

static void DoControlOptions(void) {
    int old_key_map_index;
    int not_first_time;
    int result;
    int i;
    tPath_name the_path;
    char s[256];
    FILE* f;

    old_key_map_index = gKey_map_index;
    not_first_time = 0;
    memcpy(gOrig_key_mapping, gKey_mapping, sizeof(gKey_mapping));
    gThe_interface_spec__options = (tU8*)&gInterface_0065ca90;

    PathCat(the_path, gApplication_path, "KEYNAMES.TXT");
    f = DRfopen(the_path, "rt");
    if (f == NULL) {
        FatalError(kFatalError_CantOpenKeyNamesFile);
    }
    for (i = 0; i < CARPOCALYPSE2_ASIZE(gOptions_key_names); i++) {
        PFfgets(s, sizeof(s), f);
        StripControls(s);
        gOptions_key_names[i] = BrMemAllocate(strlen(s) + 1, kMem_misc);
        strcpy(gOptions_key_names[i], s);
    }
    PFfclose(f);

    LoadFont(9);
    LoadFont(11);
    LoadFont(10);
    LoadFont(12);
    gPending_entry = -1;
    gKey_count = CARPOCALYPSE2_ASIZE(gKey_defns);
    gCurrent_key = 8;
    do {
        result = DoInterfaceScreen(&gInterface_0065ca90, not_first_time, 0);
        if (result < 0) {
            FadePaletteDown();
            NetFullScreenMessage(0xe5, 0);
            FadePaletteDown();
            not_first_time = 1;
        }
    } while (result < 0);
    if (result == 0) {
        SaveKeyMapping__options();
    } else {
        memcpy(gKey_mapping, gOrig_key_mapping, sizeof(gKey_mapping));
        gKey_map_index = old_key_map_index;
    }
    DisposeFont(9);
    DisposeFont(11);
    DisposeFont(10);
    DisposeFont(12);
    FUN_004b4070();
    if (gProgram_state.racing) {
        FadePaletteDown();
    } else {
        RunFlic(0xab);
    }
}
#endif

// FUNCTION: CARMA2_HW 0x004b39f0
void C2_NAKED C2_HOOK_FASTCALL DoOptions(void) {
#ifndef CARPOCALYPSE2_MATCHING

    /* A relict from Carmageddon 1. The game never calls it, and its pictures are not in the data. */
    PrintMemoryDump(0, "BEFORE ENTERING OPTIONS");
    PreloadBunchOfFlics(1);
    switch (DoInterfaceScreen(&gInterface_0065cd70, 0, gProgram_state.track_spec.the_actor != NULL ? 2 : 1)) {
    case 0:
        DoSoundOptions();
        break;
    case 1:
        DoGraphicsOptions();
        break;
    case 2:
        DoControlOptions();
        break;
    default:
        break;
    }
    UnlockBunchOfFlics(1);
    PrintMemoryDump(0, "AFTER ENTERING OPTIONS");
#else
    __asm {
            sub esp, 0x208
            mov edx, offset gMatchFloat_0065cf04
            xor ecx, ecx
            push ebx
            push ebp
            push esi
            push edi
            call PrintMemoryDump
            mov ebp, 1
            mov ecx, ebp
            call PreloadBunchOfFlics
            mov edi, dword ptr [gProgram_state+0x1bb4]
            xor ebx, ebx
            xor eax, eax
            cmp edi, ebx
            setne al
            inc eax
            xor edx, edx
            push eax
            mov ecx, offset gInterface_0065cd70
            call DoInterfaceScreen
            mov edi, 3
            cmp eax, edi
            jge L004b3ea1
            sub eax, ebx
            je L004b3e7b
            dec eax
            je L004b3cba
            dec eax
            jne L004b3ea1
            mov ecx, dword ptr [gKey_map_index]
            mov esi, offset gKey_mapping
            mov dword ptr [esp + 0x10], ecx
            mov ecx, 0x4d
            mov edi, offset gOrig_key_mapping
            push 0x655ac8
            rep movsd
            mov edx, offset gApplication_path
            lea ecx, [esp + 0x11c]
            mov dword ptr [esp + 0x18], ebx
            mov dword ptr [gThe_interface_spec__options], 0x65ca90
            call PathCat
            mov edx, 0x58f9e0
            lea ecx, [esp + 0x118]
            call DRfopen
            mov ebp, eax
            cmp ebp, ebx
            jne L004b3ab2
            push 0x6a
            call FatalError
            add esp, 4
    L004b3ab2:
            mov ebx, offset gOptions_key_names
    L004b3ab7:
            push ebp
            mov edx, 0x100
            lea ecx, [esp + 0x1c]
            call PFfgets
            lea ecx, [esp + 0x18]
            call StripControls
            lea edi, [esp + 0x18]
            or ecx, 0xffffffff
            xor eax, eax
            push 0xfd
            repne scasb
            not ecx
            push ecx
            call BrMemAllocate
            mov edx, eax
            lea edi, [esp + 0x20]
            or ecx, 0xffffffff
            xor eax, eax
            add esp, 8
            mov dword ptr [ebx], edx
            repne scasb
            not ecx
            sub edi, ecx
            add ebx, 4
            mov eax, ecx
            mov esi, edi
            mov edi, edx
            shr ecx, 2
            rep movsd
            mov ecx, eax
            and ecx, 3
            cmp ebx, offset gPending_entry
            rep movsb
            jl L004b3ab7
            mov ecx, ebp
            call PFfclose
            mov ecx, 9
            call LoadFont
            mov ecx, 0xb
            call LoadFont
            mov ecx, 0xa
            call LoadFont
            mov ecx, 0xc
            call LoadFont
            mov dword ptr [gPending_entry], 0xffffffff
            mov dword ptr [gKey_count], 0x12
            mov dword ptr [gCurrent_key], 8
    L004b3b67:
            mov ecx, dword ptr [esp + 0x14]
            xor edx, edx
            test ecx, ecx
            push 0
            mov ecx, offset gInterface_0065ca90
            setne dl
            call DoInterfaceScreen
            mov esi, eax
            test esi, esi
            jge L004b3ba6
            call FadePaletteDown
            xor edx, edx
            mov ecx, 0xe5
            call NetFullScreenMessage
            call FadePaletteDown
            test esi, esi
            mov dword ptr [esp + 0x14], 1
            jl L004b3b67
    L004b3ba6:
            je L004b3bc8
            mov ecx, 0x4d
            mov esi, offset gOrig_key_mapping
            mov edi, offset gKey_mapping
            rep movsd
            mov ecx, dword ptr [esp + 0x10]
            mov dword ptr [gKey_map_index], ecx
            jmp L004b3c61
    L004b3bc8:
            push 0x655ab8
            mov edx, offset gApplication_path
            lea ecx, [esp + 0x1c]
            call PathCat
            mov dl, byte ptr [gKey_map_index]
            lea edi, [esp + 0x18]
            or ecx, 0xffffffff
            xor eax, eax
            add dl, 0x30
            repne scasb
            not ecx
            lea eax, [esp + 0x18]
            dec ecx
            sub eax, 5
            mov byte ptr [ecx + eax], dl
            lea ecx, [esp + 0x18]
            call PDFileUnlock
            mov edx, 0x655ab4
            lea ecx, [esp + 0x18]
            call DRfopen
            mov esi, eax
            test esi, esi
            jne L004b3c23
            push 9
            call FatalError
            add esp, 4
    L004b3c23:
            mov edi, offset gKey_mapping
    L004b3c28:
            mov ecx, dword ptr [edi]
            push ecx
            push 0x58f418
            push esi
            call fprintf
            add esp, 0xc
            push esi
            push 0xd
            call fputc
            add esp, 8
            push esi
            push 0xa
            call fputc
            add edi, 4
            add esp, 8
            cmp edi, 0x74b714
            jl L004b3c28
            mov ecx, esi
            call PFfclose
    L004b3c61:
            mov ecx, 9
            call DisposeFont
            mov ecx, 0xb
            call DisposeFont
            mov ecx, 0xa
            call DisposeFont
            mov ecx, 0xc
            call DisposeFont
            call FUN_004b4070
            mov eax, dword ptr [gProgram_state+0x28]
            test eax, eax
            je L004b3ca6
            call FadePaletteDown
            mov ebp, 1
            jmp L004b3ea1
    L004b3ca6:
            mov ecx, 0xab
            call RunFlic
            mov ebp, 1
            jmp L004b3ea1
    L004b3cba:
            mov ecx, 0xc
            mov dword ptr [gThe_interface_spec__options], 0x65c780
            mov dword ptr [gLast_graph_sel__options], 0xffffffff
            call LoadFont
            call GetCarSimplificationLevel
            mov esi, 2
            cmp eax, esi
            jl L004b3ce7
            dec eax
    L004b3ce7:
            mov dword ptr [gDial_flic_options+0x8], eax
            call GetCarTexturingLevel
            sub eax, ebx
            je L004b3d0b
            dec eax
            je L004b3d03
            dec eax
            jne L004b3d11
            mov dword ptr [gDial_flic_options+0x28], ebx
            jmp L004b3d11
    L004b3d03:
            mov dword ptr [gDial_flic_options+0x28], ebp
            jmp L004b3d11
    L004b3d0b:
            mov dword ptr [gDial_flic_options+0x28], esi
    L004b3d11:
            call GetShadowLevel
            sub eax, ebx
            je L004b3d2d
            dec eax
            je L004b3d25
            mov dword ptr [gDial_flic_options+0x48], ebx
            jmp L004b3d33
    L004b3d25:
            mov dword ptr [gDial_flic_options+0x48], ebp
            jmp L004b3d33
    L004b3d2d:
            mov dword ptr [gDial_flic_options+0x48], esi
    L004b3d33:
            call GetWallTexturingLevel
            sub eax, ebx
            je L004b3d52
            dec eax
            je L004b3d4a
            dec eax
            jne L004b3d58
            mov dword ptr [gDial_flic_options+0x68], ebx
            jmp L004b3d58
    L004b3d4a:
            mov dword ptr [gDial_flic_options+0x68], ebp
            jmp L004b3d58
    L004b3d52:
            mov dword ptr [gDial_flic_options+0x68], esi
    L004b3d58:
            call GetRoadTexturingLevel
            sub eax, ebx
            je L004b3d6c
            dec eax
            jne L004b3d72
            mov dword ptr [gDial_flic_options+0x88], ebx
            jmp L004b3d72
    L004b3d6c:
            mov dword ptr [gDial_flic_options+0x88], esi
    L004b3d72:
            call GetYon
            fld dword ptr [gUNK_0058a6e0]
            fxch st(1)
            fstp dword ptr [esp + 0x10]
            fsub dword ptr [esp + 0x10]
            fmul dword ptr [gFloat_0058a6e4]
            call _ftol
            cmp eax, edi
            mov dword ptr [gDial_flic_options+0xa8], eax
            jle L004b3da1
            mov dword ptr [gDial_flic_options+0xa8], edi
    L004b3da1:
            call GetYonFactor
            fcom dword ptr [gFloat_0058a6e8]
            fnstsw ax
            test ah, 1
            jne L004b3dbd
            fstp st(0)
            mov dword ptr [gDial_flic_options+0xc8], ebx
            jmp L004b3ded
    L004b3dbd:
            fcom dword ptr [gFloat_0058a6ec]
            fnstsw ax
            test ah, 1
            jne L004b3dd4
            fstp st(0)
            mov dword ptr [gDial_flic_options+0xc8], ebp
            jmp L004b3ded
    L004b3dd4:
            fcomp dword ptr [gFloat_0058a6f0]
            mov dword ptr [gDial_flic_options+0xc8], esi
            fnstsw ax
            test ah, 1
            je L004b3ded
            mov dword ptr [gDial_flic_options+0xc8], edi
    L004b3ded:
            call GetSkyTextureOn
            neg eax
            sbb eax, eax
            inc eax
            mov dword ptr [gDial_flic_options+0xe8], eax
            call GetDepthCueingOn
            neg eax
            sbb eax, eax
            inc eax
            mov dword ptr [gDial_flic_options+0x108], eax
            call GetAccessoryRendering
            neg eax
            sbb eax, eax
            inc eax
            mov dword ptr [gDial_flic_options+0x128], eax
            call GetSmokeOn
            neg eax
            sbb eax, eax
            inc eax
            mov dword ptr [gDial_flic_options+0x148], eax
            call GetSoundDetailLevel
            sub esi, eax
            xor edx, edx
            push ebx
            mov ecx, offset gInterface_0065c780
            mov dword ptr [gDial_flic_options+0x168], esi
            call DoInterfaceScreen
            test eax, eax
            jne L004b3e4c
            call FUN_004b3ec0
    L004b3e4c:
            cmp dword ptr [gProgram_state+0x28], ebx
            je L004b3e65
            call FadePaletteDown
            mov ecx, 0xc
            call DisposeFont
            jmp L004b3ea1
    L004b3e65:
            mov ecx, 0xa1
            call RunFlic
            mov ecx, 0xc
            call DisposeFont
            jmp L004b3ea1
    L004b3e7b:
            push ebx
            xor edx, edx
            mov ecx, offset gInterface_0065c068
            call DoInterfaceScreen
            cmp dword ptr [gProgram_state+0x28], ebx
            je L004b3e97
            call FadePaletteDown
            jmp L004b3ea1
    L004b3e97:
            mov ecx, 0x97
            call RunFlic
    L004b3ea1:
            mov ecx, ebp
            call UnlockBunchOfFlics
            mov edx, offset gMatchFloat_0065ceec
            xor ecx, ecx
            call PrintMemoryDump
            pop edi
            pop esi
            pop ebp
            pop ebx
            add esp, 0x208
            ret
            nop
    }
#endif
}

// FUNCTION: CARMA2_HW 0x004b4020
void C2_HOOK_FASTCALL StripControls(char* pStr) {
    int i;
    int len;

    len = strlen(pStr);
    for (i = 0; i < len; i++) {
        if ((tU8)pStr[i] < 0x20 /* ' ' */) {
#ifdef CARPOCALYPSE2_FIX_BUGS
            memmove(&pStr[i], &pStr[i + 1], (len - i) * sizeof(char));
#else
            memcpy(&pStr[i], &pStr[i + 1], (len - i) * sizeof(char));
#endif
            len--;
#ifdef CARPOCALYPSE2_FIX_BUGS
            /* correctly handle stripping consecutive control characters */
            i--;
#endif
        }
    }
}

void C2_HOOK_FASTCALL LoadKeyNames(void) {
    int i;
    FILE* f;
    tPath_name the_path;
    char s[256];

    PathCat(the_path, gApplication_path, "KEYNAMES.TXT");
    f = DRfopen(the_path, "rt");
    if (f == NULL) {
        FatalError(kFatalError_CantOpenKeyNamesFile);
    }
    for (i = 0; i < CARPOCALYPSE2_ASIZE(gKey_names); i++) {
        PFfgets(s, sizeof(s), f);
        StripControls(s);
        gKey_names[i] = BrMemAllocate(strlen(s) + 1, kMem_misc);
        strcpy(gKey_names[i], s);
    }
    PFfclose(f);
}

void C2_HOOK_FASTCALL DisposeKeyNames(void) {
    int i;

    for (i = 0; i < CARPOCALYPSE2_ASIZE(gKey_names); i++) {
        BrMemFree(gKey_names[i]);
    }
}

// FUNCTION: CARMA2_HW 0x004b4070
void C2_NAKED C2_HOOK_FASTCALL FUN_004b4070(void) {
#ifndef CARPOCALYPSE2_MATCHING
    char** p;

    p = gOptions_key_names;
    do {
        BrMemFree(*p);
        p++;
    } while (p < &gOptions_key_names[CARPOCALYPSE2_ASIZE(gOptions_key_names)]);
#else
    __asm {
            push esi
            mov esi, offset gOptions_key_names
    L004b4076:
            mov eax, dword ptr [esi]
            push eax
            call BrMemFree
            add esi, 4
            add esp, 4
            cmp esi, offset gPending_entry
            jl L004b4076
            pop esi
            ret
            nop
            nop
    }
#endif
}

void C2_HOOK_FASTCALL BackupKeyMappings(void) {
    int i;

    gOrig_key_map_index = gKey_map_index;

    C2_HOOK_BUG_ON(CARPOCALYPSE2_ASIZE(gBackup_key_mappings) != 4);
    C2_HOOK_BUG_ON(sizeof(gKey_mapping) != 4 * 77);

    for (i = 0; i < CARPOCALYPSE2_ASIZE(gBackup_key_mappings); i++) {

        gKey_map_index = i;
        LoadKeyMapping();
        memcpy(gBackup_key_mappings[i],
            gKey_mapping,
            sizeof(gKey_mapping));
    }
    gKey_map_index = gOrig_key_map_index;
    memcpy(gKey_mapping,
        gBackup_key_mappings[gKey_map_index],
        sizeof(gKey_mapping));
}

// GLOBAL: CARMA2_HW 0x0058a6f4
float gUNK_0058a6f4 = 5.0f;

// GLOBAL: CARMA2_HW 0x0058a6e0
float gUNK_0058a6e0 = 35.0f;

// FUNCTION: CARMA2_HW 0x004b3ec0
void C2_NAKED C2_HOOK_FASTCALL FUN_004b3ec0(void) {
#ifndef CARPOCALYPSE2_MATCHING
    int level;

    SetCarSimplificationLevel(gDial_flic_options[0].selected >= 2 ? gDial_flic_options[0].selected + 1 : gDial_flic_options[0].selected);
    level = -1;
    switch (gDial_flic_options[1].selected) {
    case 0: level = 2; break;
    case 1: level = 1; break;
    case 2: level = 0; break;
    }
    if (level != -1) {
        SetCarTexturingLevel(level);
    }
    level = -1;
    switch (gDial_flic_options[2].selected) {
    case 0: level = 3; break;
    case 1: level = 1; break;
    case 2: level = 0; break;
    }
    if (level != -1) {
        SetShadowLevel(level);
    }
    level = -1;
    switch (gDial_flic_options[3].selected) {
    case 0: level = 2; break;
    case 1: level = 1; break;
    case 2: level = 0; break;
    }
    if (level != -1) {
        SetWallTexturingLevel(level);
    }
    level = -1;
    switch (gDial_flic_options[4].selected) {
    case 0: level = 1; break;
    case 2: level = 0; break;
    }
    if (level != -1) {
        SetRoadTexturingLevel(level);
    }
    SetYon(gUNK_0058a6e0 - (float)gDial_flic_options[5].selected * gUNK_0058a6f4);
    switch (gDial_flic_options[6].selected) {
    case 0:
        SetYonFactor(1.0f);
        break;
    case 1:
        SetYonFactor(0.5f);
        break;
    case 2:
        SetYonFactor(0.25f);
        break;
    case 3:
        SetYonFactor(0.125f);
        break;
    default:
        break;
    }
    SetSkyTextureOn(1 - gDial_flic_options[7].selected);
    SetDepthCueingOn(1 - gDial_flic_options[8].selected);
    SetAccessoryRendering(1 - gDial_flic_options[9].selected);
    SetSmokeOn(1 - gDial_flic_options[10].selected);
    SetSoundDetailLevel(2 - gDial_flic_options[11].selected);
    SaveOptions();
#else
    __asm {
            mov ecx, dword ptr [gDial_flic_options+0x8]
            cmp ecx, 2
            jl L004b3ecc
            inc ecx
    L004b3ecc:
            call SetCarSimplificationLevel
            mov eax, dword ptr [gDial_flic_options+0x28]
            sub eax, 0
            je L004b3eec
            dec eax
            je L004b3ee5
            dec eax
            jne L004b3ef6
            xor ecx, ecx
            jmp L004b3ef1
    L004b3ee5:
            mov ecx, 1
            jmp L004b3ef1
    L004b3eec:
            mov ecx, 2
    L004b3ef1:
            call SetCarTexturingLevel
    L004b3ef6:
            mov eax, dword ptr [gDial_flic_options+0x48]
            sub eax, 0
            je L004b3f11
            dec eax
            je L004b3f0a
            dec eax
            jne L004b3f1b
            xor ecx, ecx
            jmp L004b3f16
    L004b3f0a:
            mov ecx, 1
            jmp L004b3f16
    L004b3f11:
            mov ecx, 3
    L004b3f16:
            call SetShadowLevel
    L004b3f1b:
            mov eax, dword ptr [gDial_flic_options+0x68]
            sub eax, 0
            je L004b3f36
            dec eax
            je L004b3f2f
            dec eax
            jne L004b3f40
            xor ecx, ecx
            jmp L004b3f3b
    L004b3f2f:
            mov ecx, 1
            jmp L004b3f3b
    L004b3f36:
            mov ecx, 2
    L004b3f3b:
            call SetWallTexturingLevel
    L004b3f40:
            mov eax, dword ptr [gDial_flic_options+0x88]
            sub eax, 0
            je L004b3f53
            sub eax, 2
            jne L004b3f5d
            xor ecx, ecx
            jmp L004b3f58
    L004b3f53:
            mov ecx, 1
    L004b3f58:
            call SetRoadTexturingLevel
    L004b3f5d:
            fild dword ptr [gDial_flic_options+0xa8]
            push ecx
            fmul dword ptr [gUNK_0058a6f4]
            fsubr dword ptr [gUNK_0058a6e0]
            _emit 0xd9
        _emit 0x1c
        _emit 0x24
            call SetYon
            mov eax, dword ptr [gDial_flic_options+0xc8]
            cmp eax, 3
            ja L004b3fa8
            jmp dword ptr [eax*4 + 0x4b4004]
            push 0x3f800000
            jmp L004b3fa3
            push 0x3f000000
            jmp L004b3fa3
            push 0x3e800000
            jmp L004b3fa3
            push 0x3e000000
    L004b3fa3:
            call SetYonFactor
    L004b3fa8:
            mov eax, dword ptr [gDial_flic_options+0xe8]
            mov ecx, 1
            sub ecx, eax
            call SetSkyTextureOn
            mov edx, dword ptr [gDial_flic_options+0x108]
            mov ecx, 1
            sub ecx, edx
            call SetDepthCueingOn
            mov eax, dword ptr [gDial_flic_options+0x128]
            mov ecx, 1
            sub ecx, eax
            call SetAccessoryRendering
            mov edx, dword ptr [gDial_flic_options+0x148]
            mov ecx, 1
            sub ecx, edx
            call SetSmokeOn
            mov eax, dword ptr [gDial_flic_options+0x168]
            mov ecx, 2
            sub ecx, eax
            call SetSoundDetailLevel
            jmp SaveOptions
            _emit 0x89
            _emit 0x3f
            _emit 0x4b
            _emit 0x00
            _emit 0x90
            _emit 0x3f
            _emit 0x4b
            _emit 0x00
            _emit 0x97
            _emit 0x3f
            _emit 0x4b
            _emit 0x00
            _emit 0x9e
            _emit 0x3f
            _emit 0x4b
            _emit 0x00
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
            _emit 0x90
    }
#endif
}
