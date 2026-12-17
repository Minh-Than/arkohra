#ifndef APP_CONFIGS_H
#define APP_CONFIGS_H

#include <stdbool.h>
#include <sys/param.h>
#include "data/app_configs/aspect_ratio.h"

typedef struct
{
  int           screen_width, framerate;
  char          ffmpeg_path[MAXPATHLEN], recent_project[MAXPATHLEN];
  float         scroll_speed, music_volume, hit_volume;
  AspectRatio   screen_ratio;
  bool          kohra, colorblind, show_framerate, vsync, highdpi;

  float kohra_speed, kohra_scale;

  bool should_recalibrate_camera;
  bool should_apply_screen_scale;
  bool should_apply_music_volume;
  bool should_apply_cap_framerate;
} AppConfigs;

AppConfigs app_configs_init();
bool app_configs_handle_inputs(AppConfigs *app_configs);
void app_configs_write_to_file(AppConfigs *app_configs);

#endif // APP_CONFIGS_H
