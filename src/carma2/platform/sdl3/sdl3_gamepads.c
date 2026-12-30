/*
 * Starts the gamepads of SDL.
 *
 * On Windows SDL looks for them with DirectInput, too, and DirectInput asks every input device for its name, keyboards
 * included. A device that does not answer costs some seconds for each of its interfaces, and all that time there was no
 * window. So a thread tries DirectInput first, while the game is already running. If that takes too long, SDL has to do
 * without DirectInput: it still finds the gamepads with XInput and those that it knows itself (PlayStation, Switch).
 *
 * A value in the environment variable SDL_JOYSTICK_DIRECTINPUT decides instead of this test: 0 without DirectInput, 1
 * with it, no matter how long it takes.
 */
#include "sdl3_input.h"

#include "errors.h"

#include <SDL3/SDL.h>

#ifdef SDL_PLATFORM_WINDOWS
#define COBJMACROS
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <objbase.h>
#include <initguid.h>
#include <dinput.h>

/* A computer that works well needs less than 200 ms. */
#define DIRECTINPUT_PATIENCE 3000

static HANDLE gDirectInput_thread;
static Uint64 gDirectInput_start;
#endif

static bool gGamepads_started;

static void InitGamepads(void) {

    gGamepads_started = true;
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        dr_dprintf("No gamepads: %s", SDL_GetError());
    }
}

#ifdef SDL_PLATFORM_WINDOWS
static BOOL CALLBACK SkipDevice(LPCDIDEVICEINSTANCEA pDevice, LPVOID pContext) {
    (void)pDevice;
    (void)pContext;
    return DIENUM_CONTINUE;
}

/* The same calls that SDL makes to look for gamepads */
static DWORD WINAPI TryDirectInput(LPVOID pContext) {
    IDirectInput8A* input;

    (void)pContext;
    if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED))) {
        return 0;
    }
    if (SUCCEEDED(CoCreateInstance(&CLSID_DirectInput8, NULL, CLSCTX_INPROC_SERVER, &IID_IDirectInput8A, (void**)&input))) {
        if (SUCCEEDED(IDirectInput8_Initialize(input, GetModuleHandleA(NULL), DIRECTINPUT_VERSION))) {
            IDirectInput8_EnumDevices(input, DI8DEVCLASS_GAMECTRL, SkipDevice, NULL, DIEDFL_ATTACHEDONLY);
        }
        IDirectInput8_Release(input);
    }
    CoUninitialize();
    return 0;
}
#endif

void carpocalypse2_StartGamepads(void) {

#ifdef SDL_PLATFORM_WINDOWS
    if (SDL_GetHint(SDL_HINT_JOYSTICK_DIRECTINPUT) == NULL) {
        gDirectInput_start = SDL_GetTicks();
        gDirectInput_thread = CreateThread(NULL, 0, TryDirectInput, NULL, 0, NULL);
        if (gDirectInput_thread != NULL) {
            return;
        }
    }
#endif
    InitGamepads();
}

void carpocalypse2_ServiceGamepads(int pWait) {

    if (gGamepads_started) {
        return;
    }
#ifdef SDL_PLATFORM_WINDOWS
    if (WaitForSingleObject(gDirectInput_thread, pWait) == WAIT_TIMEOUT) {
        if (SDL_GetTicks() - gDirectInput_start < DIRECTINPUT_PATIENCE) {
            return;
        }
        dr_dprintf("An input device does not answer DirectInput, looking for gamepads without it");
        SDL_SetHint(SDL_HINT_JOYSTICK_DIRECTINPUT, "0");
    }
    CloseHandle(gDirectInput_thread);
    gDirectInput_thread = NULL;
#else
    (void)pWait;
#endif
    InitGamepads();
}
