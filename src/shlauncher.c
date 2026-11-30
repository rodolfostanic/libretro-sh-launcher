#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "libretro.h"

#define VIDEO_WIDTH  320
#define VIDEO_HEIGHT 240

static retro_environment_t        environ_cb;
static retro_video_refresh_t      video_cb;
static retro_audio_sample_t       audio_cb;
static retro_audio_sample_batch_t audio_batch_cb;
static retro_input_poll_t         input_poll_cb;
static retro_input_state_t        input_state_cb;
static retro_log_printf_t         log_cb;

static uint16_t frame_buf[VIDEO_WIDTH * VIDEO_HEIGHT];
static bool     launched_ok = false;

static void fallback_log(enum retro_log_level level, const char *fmt, ...)
{
   va_list va;
   (void)level;
   va_start(va, fmt);
   vfprintf(stderr, fmt, va);
   va_end(va);
}

/*
 * Executes the target .sh file inside a transient systemd unit so that it
 * survives `systemctl stop replay.service`, gains exclusive DRM/KMS, ALSA,
 * and evdev access, and restarts `replay.service` when finished.
 */
static bool launch_via_systemd(const char *script_path)
{
   static const char *runner_cmd =
      "systemctl stop replay.service; "
      "if [ -x \"$1\" ]; then \"$1\"; else /bin/sh \"$1\"; fi; "
      "rc=$?; "
      "systemctl start replay.service; "
      "exit $rc";

   pid_t pid = fork();
   if (pid < 0)
   {
      log_cb(RETRO_LOG_ERROR, "[SH Launcher] fork() failed: %s\n", strerror(errno));
      return false;
   }

   if (pid == 0)
   {
      char *const argv[] = {
         "systemd-run",
         "--collect",
         "--description=SH Launcher external script",
         "/bin/sh",
         "-c",
         (char *)runner_cmd,
         "shlauncher",
         (char *)script_path,
         NULL
      };
      execvp("systemd-run", argv);
      _exit(127);
   }

   int status = 0;
   if (waitpid(pid, &status, 0) < 0)
   {
      log_cb(RETRO_LOG_ERROR, "[SH Launcher] waitpid() failed: %s\n", strerror(errno));
      return false;
   }

   if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
   {
      log_cb(RETRO_LOG_ERROR,
             "[SH Launcher] systemd-run exited with status %d\n",
             WIFEXITED(status) ? WEXITSTATUS(status) : -1);
      return false;
   }

   return true;
}

void retro_set_environment(retro_environment_t cb)
{
   struct retro_log_callback logging;
   environ_cb = cb;

   if (environ_cb && environ_cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &logging))
      log_cb = logging.log;
   else
      log_cb = fallback_log;
}

void retro_set_video_refresh(retro_video_refresh_t cb)       { video_cb = cb; }
void retro_set_audio_sample(retro_audio_sample_t cb)         { audio_cb = cb; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audio_batch_cb = cb; }
void retro_set_input_poll(retro_input_poll_t cb)             { input_poll_cb = cb; }
void retro_set_input_state(retro_input_state_t cb)           { input_state_cb = cb; }

void retro_init(void)
{
   memset(frame_buf, 0, sizeof(frame_buf));
   launched_ok = false;
}

void retro_deinit(void)
{
   launched_ok = false;
}

unsigned retro_api_version(void)
{
   return RETRO_API_VERSION;
}

void retro_get_system_info(struct retro_system_info *info)
{
   memset(info, 0, sizeof(*info));
   info->library_name     = "SH Launcher";
   info->library_version  = "1.0.0";
   info->valid_extensions = "sh";
   info->need_fullpath    = true;
   info->block_extract    = true;
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
   memset(info, 0, sizeof(*info));
   info->geometry.base_width   = VIDEO_WIDTH;
   info->geometry.base_height  = VIDEO_HEIGHT;
   info->geometry.max_width    = VIDEO_WIDTH;
   info->geometry.max_height   = VIDEO_HEIGHT;
   info->geometry.aspect_ratio = 4.0f / 3.0f;
   info->timing.fps            = 60.0;
   info->timing.sample_rate    = 48000.0;
}

void retro_set_controller_port_device(unsigned port, unsigned device)
{
   (void)port;
   (void)device;
}

void retro_reset(void) {}

void retro_run(void)
{
   if (input_poll_cb)
      input_poll_cb();

   if (video_cb)
      video_cb(frame_buf, VIDEO_WIDTH, VIDEO_HEIGHT, VIDEO_WIDTH * sizeof(uint16_t));

   if (launched_ok && environ_cb)
      environ_cb(RETRO_ENVIRONMENT_SHUTDOWN, NULL);
}

size_t retro_serialize_size(void)                { return 0; }
bool retro_serialize(void *data, size_t size)    { (void)data; (void)size; return false; }
bool retro_unserialize(const void *data, size_t size) { (void)data; (void)size; return false; }
void retro_cheat_reset(void)                     {}
void retro_cheat_set(unsigned i, bool e, const char *c) { (void)i; (void)e; (void)c; }

bool retro_load_game(const struct retro_game_info *game)
{
   enum retro_pixel_format fmt = RETRO_PIXEL_FORMAT_RGB565;

   if (!game || !game->path || game->path[0] == '\0')
   {
      log_cb(RETRO_LOG_ERROR, "[SH Launcher] Missing script path.\n");
      return false;
   }

   if (access(game->path, F_OK) != 0)
   {
      log_cb(RETRO_LOG_ERROR, "[SH Launcher] Script not found: %s (%s)\n",
             game->path, strerror(errno));
      return false;
   }

   if (environ_cb)
      environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt);

   log_cb(RETRO_LOG_INFO, "[SH Launcher] Launching script: %s\n", game->path);
   launched_ok = launch_via_systemd(game->path);
   return launched_ok;
}

bool retro_load_game_special(unsigned game_type,
      const struct retro_game_info *info, size_t num_info)
{
   (void)game_type;
   (void)info;
   (void)num_info;
   return false;
}

void retro_unload_game(void)
{
   launched_ok = false;
}

unsigned retro_get_region(void)              { return 0; }
void *retro_get_memory_data(unsigned id)     { (void)id; return NULL; }
size_t retro_get_memory_size(unsigned id)    { (void)id; return 0; }
