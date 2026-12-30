#ifndef CARPOCALYPSE2_SDL3_INPUT_H
#define CARPOCALYPSE2_SDL3_INPUT_H

#include "carpocalypse2_types.h"

#include <SDL3/SDL.h>

extern int gASCII_table[151];
extern int gASCII_shift_table[151];

extern void Win32InitInputDevice(void);

extern void KeyBegin(void);

extern void CloseDirectInput(void);

extern void PDSetKeyArray(int *pKeys, int pMark);

extern void PDReadJoysticks(void);

extern tU32 PDGetJoystickButtonStates(void);

extern void PDSetKeysFromJoystick(int *keys);

extern int GetDirectInputJoy1X(void);

extern int GetDirectInputJoy1Y(void);

extern tU32 PDGetJoy1Button1(void);

extern tU32 PDGetJoy1Button2(void);

extern tU32 PDGetJoy1Button3(void);

extern tU32 PDGetJoy1Button4(void);

extern int PDGetJoy1X(void);

extern int PDGetJoy1Y(void);

extern tU32 PDGetJoy2Button1(void);

extern tU32 PDGetJoy2Button2(void);

extern tU32 PDGetJoy2Button3(void);

extern tU32 PDGetJoy2Button4(void);

extern int PDGetJoy2X(void);

extern int PDGetJoy2Y(void);

extern void PDInitJoysticks(void);

/* Call it after SDL_Init. The gamepads may follow later, see carpocalypse2_ServiceGamepads. */
extern void carpocalypse2_StartGamepads(void);

/* Starts the gamepads that had to wait. Waits up to so many ms for them. Call it all the time. */
extern void carpocalypse2_ServiceGamepads(int pWait);

extern int carpocalypse2_FindGamepad(SDL_JoystickID pWhich);

extern void carpocalypse2_AddGamepad(SDL_JoystickID pWhich);

extern void carpocalypse2_RemoveGamepad(SDL_JoystickID pWhich);

/* NULL if there is none or the gamepads are switched off */
extern SDL_Gamepad* carpocalypse2_GetCurrentGamepad(void);

/* Sets the motors of the gamepad, call it all the time. */
extern void carpocalypse2_UpdateRumble(void);

#endif /* CARPOCALYPSE2_SDL3_INPUT_H */