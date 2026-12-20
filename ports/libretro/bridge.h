#ifndef FENIX_BRIDGE_H
#define FENIX_BRIDGE_H
#include <SDL.h>
#define MAX_SIDE 4096
#define RATE 44100
struct controls {
    Uint8 keys[512], buttons[16];
    Sint16 axes[2], mouse[5];
};
extern unsigned fenix_fps;
extern Uint8 fenix_keys[SDL_NUM_SCANCODES];
extern struct controls fenix_input;
int fenix_init_sdl(Uint32 flags, const char *hint);
int fenix_main(int argc, char **argv);
int fenix_save_state(void);
void fenix_restore_state(void);
void fenix_start(void);
void fenix_finish(void) __attribute__((noreturn));
void fenix_frame(SDL_Surface *screen);
void fenix_mix(void *unused, Uint8 *stream, int len);
void fenix_shutdown(void);
void fenix_close_sound(void);
void fenix_close_files(void);
void fenix_yield(SDL_Surface *rgb, int16_t *pcm, unsigned samples);
#endif
