#include "libretro.h"
#include "bridge.h"
#include "libco/libco.h"
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static retro_environment_t env;
static retro_video_refresh_t video;
static retro_audio_sample_batch_t batch;
static retro_audio_sample_t sample;
static retro_input_poll_t poll_input;
static retro_input_state_t input;
static cothread_t frontend, interpreter;
#ifdef _WIN32
#include <direct.h>
static char game_dir[PATH_MAX];
#else
static int game_dir = -1;
#endif
static char game[PATH_MAX];
static SDL_Surface *frame;
static int16_t *audio;
static unsigned count;
static bool finished;
struct controls fenix_input;
static struct retro_system_av_info av;

void retro_set_environment(retro_environment_t cb) { env = cb; }
void retro_set_video_refresh(retro_video_refresh_t cb) { video = cb; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { batch = cb; }
void retro_set_audio_sample(retro_audio_sample_t cb) { sample = cb; }
void retro_set_input_poll(retro_input_poll_t cb) { poll_input = cb; }
void retro_set_input_state(retro_input_state_t cb) { input = cb; }
unsigned retro_api_version(void) { return RETRO_API_VERSION; }
unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }
void retro_get_system_info(struct retro_system_info *info)
{
    *info = (struct retro_system_info){"Fenix64", "0.84.1", "dcb|dat", true, false};
}
void retro_get_system_av_info(struct retro_system_av_info *info) { *info = av; }
void retro_init(void)
{
    av = (struct retro_system_av_info){{320, 200, MAX_SIDE, MAX_SIDE, 0}, {25, RATE}};
}

/* Never run frontend callbacks on the interpreter stack. A yield with no
 * surface is the initial handshake, before the first VM instruction. */
void fenix_yield(SDL_Surface *rgb, int16_t *pcm, unsigned samples)
{
    frame = rgb;
    audio = pcm;
    count = samples;
    co_switch(frontend);
}

void fenix_finish(void)
{
    finished = true;
    for (;;) co_switch(frontend);
}

static void run_fxi(void)
{
    char *args[] = {"fxi", "-gp2x", game, NULL};
    fenix_main(3, args);
    fenix_finish();
}

/* FXI changes directory on DCB load and supports CHDIR during play. */
static bool resume(void)
{
#ifdef _WIN32
    char host[PATH_MAX];
    if (!_getcwd(host, sizeof(host))) return false;
    if (*game_dir && _chdir(game_dir)) return false;
    frontend = co_active();
    co_switch(interpreter);
    if (!_getcwd(game_dir, sizeof(game_dir))) finished = true;
    if (_chdir(host)) finished = true;
    return !finished;
#else
    int host = open(".", O_RDONLY | O_DIRECTORY);
    if (host < 0) return false;
    if (game_dir >= 0 && fchdir(game_dir)) {
        close(host);
        return false;
    }
    frontend = co_active();
    co_switch(interpreter);
    if (game_dir >= 0) close(game_dir);
    game_dir = open(".", O_RDONLY | O_DIRECTORY);
    if (fchdir(host)) finished = true;
    close(host);
    return !finished && game_dir >= 0;
#endif
}

void retro_unload_game(void)
{
    if (!interpreter) return;
    fenix_shutdown();
    co_delete(interpreter);
    interpreter = NULL;
#ifdef _WIN32
    *game_dir = 0;
#else
    if (game_dir >= 0) close(game_dir);
    game_dir = -1;
#endif
    frame = NULL;
    fenix_restore_state();
}
void retro_deinit(void) { retro_unload_game(); }

static bool start(void)
{
    finished = false;
    if (!fenix_save_state()) return false;
    interpreter = co_create(4 * 1024 * 1024, run_fxi);
    if (!interpreter) {
        fenix_restore_state();
        return false;
    }
    if (resume()) return true;
    retro_unload_game();
    return false;
}

bool retro_load_game(const struct retro_game_info *info)
{
    enum retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
    retro_unload_game();
    if (!info || !info->path) return false;
#ifdef _WIN32
    if (!_fullpath(game, info->path, sizeof(game))) return false;
#else
    if (!realpath(info->path, game)) return false;
#endif
    if (strlen(game) > 2043 ||
        !env(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format)) return false;
    retro_init();
    return start();
}

void retro_reset(void)
{
    if (!interpreter) return;
    retro_unload_game();
    if (!start()) env(RETRO_ENVIRONMENT_SHUTDOWN, NULL);
}

void retro_run(void)
{
    static const int bindings[16] = {
        RETROK_LCTRL, RETROK_a, RETROK_ESCAPE, RETROK_RETURN,
        RETROK_UP, RETROK_DOWN, RETROK_LEFT, RETROK_RIGHT,
        RETROK_SPACE, RETROK_s, RETROK_q, RETROK_w
    };
    struct controls in = {0};

    if (!interpreter) return;
    poll_input();
    for (unsigned i = 1; i < RETROK_LAST && i < sizeof(in.keys); i++)
        in.keys[i] = !!input(0, RETRO_DEVICE_KEYBOARD, 0, i);
    for (unsigned i = 0; i < 16; i++) {
        in.buttons[i] = !!input(0, RETRO_DEVICE_JOYPAD, 0, i);
        if (bindings[i]) in.keys[bindings[i]] |= in.buttons[i];
    }
    for (unsigned i = 0; i < 5; i++)
        in.mouse[i] = input(0, RETRO_DEVICE_MOUSE, 0, i == 4 ? RETRO_DEVICE_ID_MOUSE_MIDDLE : i);
    for (unsigned i = 0; i < 2; i++)
        in.axes[i] = input(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_LEFT, i);
    fenix_input = in;
    if (!resume() || !frame) {
        retro_unload_game();
        env(RETRO_ENVIRONMENT_SHUTDOWN, NULL);
        return;
    }
    if (av.geometry.base_width != frame->w || av.geometry.base_height != frame->h ||
        av.timing.fps != fenix_fps) {
        av.geometry.base_width = frame->w;
        av.geometry.base_height = frame->h;
        av.timing.fps = fenix_fps;
        env(RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO, &av);
    }
    video(frame->pixels, frame->w, frame->h, frame->pitch);
    if (batch) batch(audio, count);
    else if (sample)
        for (unsigned i = 0; i < count; i++) sample(audio[i*2], audio[i*2+1]);
}

void retro_set_controller_port_device(unsigned port, unsigned device) {}
size_t retro_serialize_size(void) { return 0; }
bool retro_serialize(void *data, size_t size) { return false; }
bool retro_unserialize(const void *data, size_t size) { return false; }
void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned index, bool enabled, const char *code) {}
bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t num) { return false; }
void *retro_get_memory_data(unsigned id) { return NULL; }
size_t retro_get_memory_size(unsigned id) { return 0; }
