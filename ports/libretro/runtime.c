#include "bridge.h"
#include "libretro.h"
#include <stdlib.h>
#include "fxi.h"

unsigned fenix_fps = 25;
Uint8 fenix_keys[SDL_NUM_SCANCODES];
static SDL_Joystick *pad;
static int pad_index = -1;
static SDL_Surface *rgb;
static double audio_fraction;
static SDL_AudioStream *audio;
static SDL_mutex *lock;
static int16_t pcm[RATE * 2];

static Uint32 initialized;

int fenix_init_sdl(Uint32 flags, const char *hint)
{
    const char *old = SDL_GetHint(hint);
    char *saved = old ? SDL_strdup(old) : NULL;
    int result;
    if (old && !saved) return -1;
    SDL_SetHintWithPriority(hint, "dummy", SDL_HINT_OVERRIDE);
    result = SDL_InitSubSystem(flags);
    SDL_ResetHint(hint);
    if (saved) {
        SDL_SetHintWithPriority(hint, saved, SDL_HINT_OVERRIDE);
        SDL_free(saved);
    }
    if (!result) initialized |= flags;
    return result;
}

void fenix_mix(void *unused, Uint8 *stream, int len)
{
    SDL_LockMutex(lock);
    if (SDL_AudioStreamAvailable(audio) > RATE)
        SDL_AudioStreamClear(audio);
    SDL_AudioStreamPut(audio, stream, len);
    SDL_UnlockMutex(lock);
}

static void read_input(void)
{
    struct controls in = fenix_input;
    Uint8 next[SDL_NUM_SCANCODES] = {0};
    int i;

    for (i = 0; i < RETROK_LAST && i < sizeof(in.keys); i++) {
        SDL_Keycode key = i;
        if (!in.keys[i]) continue;
        if (i >= RETROK_F1 && i <= RETROK_F12) key = SDLK_F1 + i - RETROK_F1;
        else if (i >= RETROK_UP && i <= RETROK_PAGEDOWN) {
            static const int nav[] = {SDLK_UP, SDLK_DOWN, SDLK_RIGHT, SDLK_LEFT,
                SDLK_INSERT, SDLK_HOME, SDLK_END, SDLK_PAGEUP, SDLK_PAGEDOWN};
            key = nav[i - RETROK_UP];
        } else if (i >= RETROK_RSHIFT && i <= RETROK_LALT) {
            static const int mods[] = {SDLK_RSHIFT, SDLK_LSHIFT, SDLK_RCTRL,
                SDLK_LCTRL, SDLK_RALT, SDLK_LALT};
            key = mods[i - RETROK_RSHIFT];
        }
        next[SDL_GetScancodeFromKey(key)] = 1;
    }
    for (i = 1; i < SDL_NUM_SCANCODES; i++) {
        SDL_Event e = {0};
        if (next[i] == fenix_keys[i]) continue;
        e.type = next[i] ? SDL_KEYDOWN : SDL_KEYUP;
        e.key.state = next[i];
        e.key.keysym.scancode = i;
        e.key.keysym.sym = SDL_GetKeyFromScancode(i);
        SDL_PushEvent(&e);
    }
    SDL_memcpy(fenix_keys, next, sizeof(next));
    SDL_SetModState((next[SDL_SCANCODE_LSHIFT] ? KMOD_LSHIFT : 0) |
                    (next[SDL_SCANCODE_RSHIFT] ? KMOD_RSHIFT : 0) |
                    (next[SDL_SCANCODE_LCTRL] ? KMOD_LCTRL : 0) |
                    (next[SDL_SCANCODE_RCTRL] ? KMOD_RCTRL : 0) |
                    (next[SDL_SCANCODE_LALT] ? KMOD_LALT : 0) |
                    (next[SDL_SCANCODE_RALT] ? KMOD_RALT : 0));
    if (screen) {
        GLODWORD(MOUSEX) = SDL_clamp((int)GLODWORD(MOUSEX) + in.mouse[0], 0, screen->w - 1);
        GLODWORD(MOUSEY) = SDL_clamp((int)GLODWORD(MOUSEY) + in.mouse[1], 0, screen->h - 1);
    }
    GLODWORD(MOUSELEFT) = in.mouse[2];
    GLODWORD(MOUSERIGHT) = in.mouse[3];
    GLODWORD(MOUSEMIDDLE) = in.mouse[4];
    if (pad) {
        for (i = 0; i < 16; i++) SDL_JoystickSetVirtualButton(pad, i, in.buttons[i]);
        for (i = 0; i < 2; i++) SDL_JoystickSetVirtualAxis(pad, i, in.axes[i]);
        SDL_JoystickUpdate();
    }
}

void fenix_start(void)
{
    pad_index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 2, 16, 0);
    if (pad_index >= 0) pad = SDL_JoystickOpen(pad_index);
    lock = SDL_CreateMutex();
    audio = SDL_NewAudioStream(AUDIO_S16SYS, 2, RATE, AUDIO_S16SYS, 2, RATE);
    if (!lock || !audio) fenix_finish();
    fenix_yield(NULL, NULL, 0);
    read_input();
}

void fenix_frame(SDL_Surface *screen)
{
    unsigned samples;
    int bytes, got;
    if (screen->w > MAX_SIDE || screen->h > MAX_SIDE) fenix_finish();
    if (!rgb || rgb->w != screen->w || rgb->h != screen->h) {
        SDL_FreeSurface(rgb);
        rgb = SDL_CreateRGBSurfaceWithFormat(0, screen->w, screen->h, 32, SDL_PIXELFORMAT_RGB888);
    }
    if (!rgb || SDL_BlitSurface(screen, NULL, rgb, NULL) < 0) fenix_finish();
    audio_fraction += (double)RATE / fenix_fps;
    samples = (unsigned)audio_fraction;
    audio_fraction -= samples;
    bytes = samples * 4;
    SDL_LockMutex(lock);
    got = SDL_AudioStreamGet(audio, pcm, bytes);
    SDL_UnlockMutex(lock);
    if (got < 0) got = 0;
    SDL_memset((char *)pcm + got, 0, bytes - got);
    fenix_yield(rgb, pcm, samples);
    read_input();
}

void fenix_shutdown(void)
{
    fenix_close_sound();
    fenix_close_files();
    if (selected_joystick) SDL_JoystickClose(selected_joystick);
    if (pad) SDL_JoystickClose(pad);
    if (pad_index >= 0) SDL_JoystickDetachVirtual(pad_index);
    if (audio) SDL_FreeAudioStream(audio);
    if (lock) SDL_DestroyMutex(lock);
    SDL_FreeSurface(rgb);
    gr_video_quit();
    if (initialized) SDL_QuitSubSystem(initialized);
    initialized = 0;
    pad = NULL;
    pad_index = -1;
    audio = NULL;
    lock = NULL;
    rgb = NULL;
    audio_fraction = 0;
    fenix_fps = 25;
    SDL_memset(fenix_keys, 0, sizeof(fenix_keys));
}
