#include "libretro.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>

static unsigned frames, samples;
static char host[PATH_MAX];

static bool directory_restored(void)
{
    char current[PATH_MAX];
    return getcwd(current, sizeof(current)) && !strcmp(host, current);
}
static bool resized, audible, stopped, fps_ok;

static bool environment(unsigned command, void *data)
{
    if (command == RETRO_ENVIRONMENT_SHUTDOWN) stopped = true;
    if (command == RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO)
        fps_ok = ((struct retro_system_av_info *)data)->timing.fps == 30;
    return true;
}

static void video(const void *pixels, unsigned w, unsigned h, size_t pitch)
{
    if (!pixels || pitch != w * 4) return;
    if (w == 640 && h == 480) resized = true;
    else if (w != 320 || h != 200) return;
    frames++;
}

static size_t audio(const int16_t *pcm, size_t count)
{
    for (size_t i = 0; i < count * 2; i++)
        if (pcm[i]) audible = true;
    samples += count;
    return count;
}

static void poll_input(void) {}
static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id)
{
    return frames == 10 && device == RETRO_DEVICE_KEYBOARD && id == RETROK_7;
}

int main(int argc, char **argv)
{
    struct retro_game_info info = {.path = argv[1]};
    retro_set_environment(environment);
    retro_set_video_refresh(video);
    retro_set_audio_sample_batch(audio);
    retro_set_input_poll(poll_input);
    retro_set_input_state(input);
    retro_init();
    if (argc != 2 || !getcwd(host, sizeof(host))) return 1;
    /* Reject a non-DCB without exiting the frontend, then start normally. */
    struct retro_game_info invalid = {.path = "ports/libretro/smoke.prg"};
    if (retro_load_game(&invalid) || !directory_restored()) return 1;
    if (!retro_load_game(&info) || !directory_restored()) return 1;
    for (int i = 0; i < 30 && !stopped; i++) {
        if (i == 5) retro_reset();
        retro_run();
        if (!directory_restored()) return 1;
        usleep(33333);
    }
    retro_unload_game();
    if (stopped || !retro_load_game(&info)) return 1;
    unsigned previous = frames;
    for (int i = 0; i < 32 && !stopped; i++) retro_run();
    if (!stopped || !directory_restored() || frames != previous + 30) return 1;
    retro_deinit();
    printf("frames=%u samples=%u resized=%d audio=%d fps_ok=%d\n",
           frames, samples, resized, audible, fps_ok);
    return frames != 60 || samples != 88200 || !resized || !audible || !fps_ok;
}
