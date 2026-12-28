#include "mainmenu.h"

#include "frontend.h"
#include "flicplay.h"
#include "globvars.h"
#include "graphics.h"
#include "globvrpb.h"
#include "network.h"
#include "sound.h"
#include "mainmenu.h"

#include "interface.h"
#include "interface-main.h"
#include "intrface.h"
#include "loading2.h"
#include "structur.h"
#include "utility.h"
#include "globvars.h"
#include <string.h>
#include "carpocalypse2_macros.h"
#include "platform.h"

#ifdef CARPOCALYPSE2_MATCHING
#include "c2_hooks.h"
#endif

// QuitVerifyStart

// QuitVerifyDone

#ifdef CARPOCALYPSE2_MATCHING
extern void C2_HOOK_FASTCALL ClearEntireScreen(void);
extern int C2_HOOK_FASTCALL DRS3StopOutletSound(tS3_outlet* pOutlet);
extern int C2_HOOK_FASTCALL DoInterfaceScreen(const tInterface_spec* pSpec, int pOptions, int pCurrent_choice);
extern void C2_HOOK_FASTCALL EndMouseCursor(void);
extern void C2_HOOK_FASTCALL FadePaletteDown(void);
extern void C2_HOOK_FASTCALL GoingBackToRaceFromInterface(void);
extern void C2_HOOK_FASTCALL GoingToInterfaceFromRace(void);
extern int C2_HOOK_FASTCALL IRandomBetween(int pA, int pB);
extern void C2_HOOK_FASTCALL LoadInterfaceStuff(int pWithin_race);
extern void C2_HOOK_FASTCALL RemoveTransientBitmaps(int pGraphically_remove_them);
extern void C2_HOOK_FASTCALL StartMouseCursor(void);
extern void C2_HOOK_FASTCALL TurnOffPanelFlics(void);
extern int gAusterity_mode;
extern tS3_outlet* gEffects_outlet;
extern int gMouse_started;
extern tProgram_state gProgram_state;
extern char g_source_exists[];
#endif
#ifdef CARPOCALYPSE2_MATCHING
extern char gData_00659270[];
extern char gData_00659274[];
#endif
#ifdef CARPOCALYPSE2_MATCHING
extern char gMatchData_00659270[];
extern char gMatchData_00659274[];
#endif
// FUNCTION: CARMA2_HW 0x00494570
void C2_HOOK_FASTCALL DoOptionsMenu(void) {
    tPlayer_status player_status;

#ifdef CARPOCALYPSE2_FIX_BUGS
    player_status = ePlayer_status_unknown;
#endif

    if (gNet_mode != eNet_mode_none) {
        player_status = gNet_players[gThis_net_player_index].player_status;
        NetPlayerStatusChanged(ePlayer_status_main_menu);
    }
    if (FrontEndProcessMenus(kFrontend_menu_options) == 0) {
        gProgram_state.prog_status = eProg_quit;
    }
    if (gNet_mode != eNet_mode_none && gNet_players[gThis_net_player_index].player_status == ePlayer_status_main_menu) {
        NetPlayerStatusChanged(player_status);
    }
}
// GLOBAL: CARMA2_HW 0x0068c850
int gMouse_was_started__mainmenu;

// GLOBAL: CARMA2_HW 0x0068c854
int gReplace_background;

// FUNCTION: CARMA2_HW 0x00494400
int C2_HOOK_FASTCALL QuitVerifyDone(int pCurrent_choice, int pCurrent_mode, int pGo_ahead, int pEscaped, int pTimed_out) {
    (void)pCurrent_mode;
    (void)pGo_ahead;
    (void)pEscaped;
    (void)pTimed_out;

    FadePaletteDown();
    TurnOnPanelFlics();
    if (gMouse_was_started__mainmenu != 0) {
        RemoveTransientBitmaps(1);
    }
    if (gReplace_background != 0) {
        if (pCurrent_choice == 0) {
            ClearEntireScreen();
        }
        PDScreenBufferSwap(0);
        FadePaletteUp();
    }
    return pCurrent_choice == 0;
}

// FUNCTION: CARMA2_HW 0x004943f0
void C2_HOOK_FASTCALL QuitVerifyStart(void) {
    FadePaletteDown();
}

// GLOBAL: CARMA2_HW 0x00659198
tFlicette gQuit_flicker_on_flics[2] = {
    { 43, { 181, 362 }, { 124, 298 } },
    { 43, { 84, 168 }, { 124, 298 } },
};

// GLOBAL: CARMA2_HW 0x006591c0
tFlicette gQuit_flicker_off_flics[2] = {
    { 42, { 181, 362 }, { 124, 298 } },
    { 42, { 84, 168 }, { 124, 298 } },
};

// GLOBAL: CARMA2_HW 0x006591e8
tFlicette gQuit_pushed_flics[2] = {
    { 135, { 181, 362 }, { 124, 298 } },
    { 45, { 84, 168 }, { 124, 298 } },
};

// GLOBAL: CARMA2_HW 0x00659210
tMouse_area gQuit_mouse_areas[2] = {
    { { 181, 362 }, { 124, 298 }, { 244, 488 }, { 144, 346 }, 0, 0, 0, NULL },
    { { 84, 168 }, { 124, 298 }, { 147, 294 }, { 144, 346 }, 1, 0, 0, NULL },
};

// GLOBAL: CARMA2_HW 0x00659270
tInterface_spec gQuit_interface_spec = {
    0, 0, 0, 0, 0, 0, 0,
    { -1, 0 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { NULL, NULL },
    { -1, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 }, { NULL, NULL },
    { -1, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { NULL, NULL },
    { -1, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { NULL, NULL },
    { 1, 1 }, { NULL, NULL },
    { 1, 1 }, { NULL, NULL },
    NULL, NULL, 0, QuitVerifyStart, NULL, QuitVerifyDone, 0, { 0, 0 }, NULL, 1, 1,
    CARPOCALYPSE2_ASIZE(gQuit_flicker_on_flics), gQuit_flicker_on_flics, gQuit_flicker_off_flics, gQuit_pushed_flics,
    CARPOCALYPSE2_ASIZE(gQuit_mouse_areas), gQuit_mouse_areas,
    0, NULL,
};

// FUNCTION: CARMA2_HW 0x00494450
int C2_NAKED C2_HOOK_FASTCALL DoVerifyQuit(int pReplace_background) {
#ifndef CARPOCALYPSE2_MATCHING
    int was_racing;
    int result;

    if (gAusterity_mode) {
        return 1;
    }
    was_racing = 0;
    if (gProgram_state.racing) {
        FadePaletteDown();
        ClearEntireScreen();
        GoingToInterfaceFromRace();
        was_racing = 1;
        gProgram_state.racing = 0;
    }
    /* One of three pictures */
    gQuit_interface_spec.first_opening_flic = 129 + IRandomBetween(1, 3);
    gMouse_was_started__mainmenu = gMouse_started;
    if (gMouse_started) {
        RemoveTransientBitmaps(1);
        EndMouseCursor();
    }
    TurnOffPanelFlics();
    gReplace_background = pReplace_background;
    DRS3StopOutletSound(gEffects_outlet);
    LoadInterfaceStuff(was_racing);
    /* The retail version does not wait for an answer: the first choice counts at once */
    result = DoInterfaceScreen(&gQuit_interface_spec, 0, 0);
    if (gMouse_was_started__mainmenu) {
        LoadInterfaceStuff(was_racing);
        StartMouseCursor();
    }
    if (was_racing) {
        GoingBackToRaceFromInterface();
        gProgram_state.racing = 1;
    }
    return result;
#else
    __asm {
            mov eax, dword ptr [gAusterity_mode]
            push esi
            xor esi, esi
            push edi
            test eax, eax
            mov edi, ecx
            je L00494467
            mov eax, 1
            pop edi
            pop esi
            ret
    L00494467:
            mov eax, dword ptr [gProgram_state+0x28]
            test eax, eax
            je L0049448e
            call FadePaletteDown
            call ClearEntireScreen
            call GoingToInterfaceFromRace
            mov esi, 1
            mov dword ptr [gProgram_state+0x28], 0
    L0049448e:
            mov edx, 3
            mov ecx, 1
            call IRandomBetween
            dec eax
            je L004944be
            dec eax
            je L004944b2
            dec eax
            jne L004944c8
            mov dword ptr [gMatchData_00659274], 0x84
            jmp L004944c8
    L004944b2:
            mov dword ptr [gMatchData_00659274], 0x83
            jmp L004944c8
    L004944be:
            mov dword ptr [gMatchData_00659274], 0x82
    L004944c8:
            mov eax, dword ptr [gMouse_started]
            test eax, eax
            mov dword ptr [gMouse_was_started__mainmenu], eax
            je L004944e5
            mov ecx, 1
            call RemoveTransientBitmaps
            call EndMouseCursor
    L004944e5:
            call TurnOffPanelFlics
            mov ecx, dword ptr [gEffects_outlet]
            mov dword ptr [gReplace_background], edi
            call DRS3StopOutletSound
            mov ecx, esi
            call LoadInterfaceStuff
            xor edx, edx
            mov ecx, offset gMatchData_00659270
            push 0
            call DoInterfaceScreen
            mov edi, eax
            mov eax, dword ptr [gMouse_was_started__mainmenu]
            test eax, eax
            je L00494527
            mov ecx, esi
            call LoadInterfaceStuff
            call StartMouseCursor
    L00494527:
            test esi, esi
            je L0049453a
            call GoingBackToRaceFromInterface
            mov dword ptr [gProgram_state+0x28], 1
    L0049453a:
            mov eax, edi
            pop edi
            pop esi
            ret
            nop
    }
#endif
}

// FUNCTION: CARMA2_HW 0x00494540
void C2_HOOK_FASTCALL DoMainScreen(void) {
    int result;

    StartMusicTrack(0x270e);

    result = FrontEndProcessMenus(kFrontend_menu_main);

    switch (result) {
    case 0:
        gProgram_state.prog_status = eProg_quit;
        break;
    case 1:
        gProgram_state.prog_status = eProg_game_starting;
        break;
    }
}

// DoOptionsMenu