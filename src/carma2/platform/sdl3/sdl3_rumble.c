/*
 * Force feedback with the motors of a gamepad.
 *
 * The original passes the effects of DATA/FFB.ifr, the forces of collisions and the forces of the steering wheel to
 * DirectInput. A gamepad has a slow and a fast motor instead. They show the effects and the collisions. A force that
 * pulls the stick to one side, or a friction, has no equivalent there.
 */
#include "sdl3_input.h"

#include "sdl3.h"

#include "globvars.h"
#include "joystick.h"
#include "loading.h"
#include "platform.h"
#include "utility.h"

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>

/* The levels of the effects run from 0 to 10000. */
#define FULL_LEVEL 10000.f

/* A motor needs some time to start, so shorter effects are stretched. */
#define SHORTEST_EFFECT 100

/* An effect that vibrates faster than this is for the fast motor. */
#define FAST_PERIOD 12000

typedef struct tRumble_effect {
    char name[32];
    int magnitude;
    int attack_level;
    int fade_level;
    int attack_duration; /* The times are in ms. */
    int fade_duration;
    int duration;
    int endless;
    int period; /* in microseconds, 0 for a single push */
} tRumble_effect;

typedef enum tRumble_source {
    eRumble_source_powerup = 0,
    eRumble_source_instant = 1,
    eRumble_source_collision = 2,
    eRumble_source_COUNT = 3,
} tRumble_source;

static tRumble_effect gRumble_effects[16];
static int gCount_rumble_effects = -1;
static tRumble_effect gCollision_effect;
static struct {
    const tRumble_effect* effect;
    Uint64 start;
} gPlaying[eRumble_source_COUNT];
static int gRumble_gain = 50;

/* The file has the letters "ifpr" and the number of effects. An effect consists of its size, its name, its type and
 * texts, where a value follows the name of a parameter. */
static void LoadEffects(void) {
    tPath_name path;
    char data[8192 + 1];
    FILE* f;
    size_t size;
    size_t position;
    Uint32 effect_size;

    gCount_rumble_effects = 0;
    PathCat(path, gApplication_path, "FFB.ifr");
    f = DRfopen(path, "rb");
    if (f == NULL) {
        return;
    }
    size = PFfread(data, 1, sizeof(data) - 1, f);
    PFfclose(f);
    data[size] = '\0';
    if (size < 8 || memcmp(data, "ifpr", 4) != 0) {
        return;
    }
    for (position = 8; position + 4 < size && gCount_rumble_effects < SDL_arraysize(gRumble_effects); position += effect_size) {
        tRumble_effect* effect = &gRumble_effects[gCount_rumble_effects];
        const char* text = data + position + 4;
        const char* end;

        memcpy(&effect_size, data + position, 4);
        effect_size = SDL_Swap32LE(effect_size);
        if (effect_size <= 4 || effect_size > size - position) {
            break;
        }
        end = data + position + effect_size;
        memset(effect, 0, sizeof(*effect));
        SDL_strlcpy(effect->name, text, sizeof(effect->name));
        for (;;) {
            const char* value = text + strlen(text) + 1;

            if (value >= end) {
                break;
            }
            if (strcmp(text, "Magnitude") == 0) {
                effect->magnitude = atoi(value);
            } else if (strcmp(text, "AttackLevel") == 0) {
                effect->attack_level = atoi(value);
            } else if (strcmp(text, "FadeLevel") == 0) {
                effect->fade_level = atoi(value);
            } else if (strcmp(text, "AttackDuration") == 0) {
                effect->attack_duration = atoi(value) / 1000;
            } else if (strcmp(text, "FadeDuration") == 0) {
                effect->fade_duration = atoi(value) / 1000;
            } else if (strcmp(text, "Duration") == 0) {
                effect->duration = atoi(value) / 1000;
            } else if (strcmp(text, "InfiniteDuration") == 0) {
                effect->endless = atoi(value);
            } else if (strcmp(text, "Period") == 0) {
                effect->period = atoi(value);
            }
            text = value;
        }
        if (effect->duration > 0 && effect->duration < SHORTEST_EFFECT) {
            effect->attack_duration = effect->attack_duration * SHORTEST_EFFECT / effect->duration;
            effect->fade_duration = effect->fade_duration * SHORTEST_EFFECT / effect->duration;
            effect->duration = SHORTEST_EFFECT;
        }
        gCount_rumble_effects += 1;
    }
}

static const tRumble_effect* FindEffect(const char* pName) {
    int i;

    if (gCount_rumble_effects < 0) {
        LoadEffects();
    }
    for (i = 0; i < gCount_rumble_effects; i++) {
        if (SDL_strcasecmp(gRumble_effects[i].name, pName) == 0) {
            return &gRumble_effects[i];
        }
    }
    return NULL;
}

static void StartEffect(tRumble_source pSource, const tRumble_effect* pEffect) {

    if (pEffect != NULL && carpocalypse2_GetCurrentGamepad() != NULL) {
        gPlaying[pSource].effect = pEffect;
        gPlaying[pSource].start = SDL_GetTicks();
    }
}

static float GetLevel(const tRumble_effect* pEffect, int pTime) {
    int left = pEffect->duration - pTime;

    if (pTime < pEffect->attack_duration) {
        return pEffect->attack_level + (float)(pEffect->magnitude - pEffect->attack_level) * pTime / pEffect->attack_duration;
    }
    if (!pEffect->endless && left < pEffect->fade_duration) {
        return pEffect->fade_level + (float)(pEffect->magnitude - pEffect->fade_level) * left / pEffect->fade_duration;
    }
    return (float)pEffect->magnitude;
}

/* A weak motor does not turn at all, so the weak effects need more than their share. */
static Uint16 GetMotorSpeed(float pLevel) {

    return (Uint16)(SDL_sqrtf(SDL_clamp(pLevel / FULL_LEVEL * gRumble_gain / 100.f, 0.f, 1.f)) * 0xffff);
}

void carpocalypse2_UpdateRumble(void) {
    static SDL_Gamepad* last_gamepad;
    static Uint16 last_slow;
    static Uint16 last_fast;
    static Uint64 last_time;
    SDL_Gamepad* gamepad = carpocalypse2_GetCurrentGamepad();
    Uint64 now = SDL_GetTicks();
    float slow_level = 0.f;
    float fast_level = 0.f;
    Uint16 slow;
    Uint16 fast;
    int i;

    for (i = 0; i < eRumble_source_COUNT; i++) {
        const tRumble_effect* effect = gPlaying[i].effect;
        int time;
        float level;

        if (effect == NULL) {
            continue;
        }
        time = (int)(now - gPlaying[i].start);
        if (gamepad == NULL || (!effect->endless && time >= effect->duration)) {
            gPlaying[i].effect = NULL;
            continue;
        }
        level = GetLevel(effect, time);
        if (effect->period == 0 || effect->period >= FAST_PERIOD) {
            slow_level = SDL_max(slow_level, level);
        }
        if ((effect->period != 0 && effect->period < FAST_PERIOD) || i == eRumble_source_collision) {
            fast_level = SDL_max(fast_level, level);
        }
    }
    slow = GetMotorSpeed(slow_level);
    fast = GetMotorSpeed(fast_level);
    if (gamepad == last_gamepad) {
        int still = slow == 0 && fast == 0;

        /* A command takes some time on its way to the gamepad. The motors stop on their own after the last one, so
         * it must be repeated as long as they run. */
        if (still ? last_slow == 0 && last_fast == 0
                : now - last_time < (slow == last_slow && fast == last_fast ? 200u : 16u)) {
            return;
        }
    }
    if (gamepad != NULL) {
        SDL_RumbleGamepad(gamepad, slow, fast, slow != 0 || fast != 0 ? 400 : 0);
    }
    last_gamepad = gamepad;
    last_slow = slow;
    last_fast = fast;
    last_time = now;
}

void C2_HOOK_FASTCALL carpocalypse2_PlayExclusiveRumble(const char* pEffect_name, int pRestart) {
    const tRumble_effect* effect = FindEffect(pEffect_name);

    if (effect == NULL || (!pRestart && effect->endless && gPlaying[eRumble_source_powerup].effect == effect)) {
        return;
    }
    StartEffect(eRumble_source_powerup, effect);
}

void C2_HOOK_FASTCALL carpocalypse2_StopExclusiveRumble(void) {

    gPlaying[eRumble_source_powerup].effect = NULL;
}

void C2_HOOK_FASTCALL PDPlayFFBEffect(const char* effectName) {

    StartEffect(eRumble_source_instant, FindEffect(effectName));
}

/* The game limits the force to a small range near the maximum and also reports a car that lies on its roof or touches
 * a wall. Such a contact shall only be felt when it begins. */
int C2_HOOK_FASTCALL SetJoystickFFBCollisionForce(long pMagnitude, long pDirection) {
    static Uint64 last_contact;
    Uint64 now = SDL_GetTicks();
    int in_contact = now - last_contact < 100;
    float lowest = Force_feedback_lower_limit / gForce_feedback_upper_limit * FULL_LEVEL;
    float strength = lowest < FULL_LEVEL ? SDL_clamp((pMagnitude - lowest) / (FULL_LEVEL - lowest), 0.f, 1.f) : 1.f;

    (void)pDirection;
    last_contact = now;
    if (in_contact && strength < .05f) {
        return 0;
    }
    gCollision_effect.magnitude = (int)((.3f + .7f * strength) * FULL_LEVEL);
    gCollision_effect.duration = 200;
    gCollision_effect.fade_duration = 100;
    StartEffect(eRumble_source_collision, &gCollision_effect);
    return 1;
}

void C2_HOOK_FASTCALL SetAllFFBEffectsGain(int pGain) {

    gRumble_gain = pGain;
}

int C2_HOOK_FASTCALL SetJoystickFFBForce(int pMagnitude) {
    (void)pMagnitude;
    return 0;
}

int C2_HOOK_FASTCALL SetJoystickFFBSteeringForce(int pMagnitude) {
    (void)pMagnitude;
    return 0;
}
