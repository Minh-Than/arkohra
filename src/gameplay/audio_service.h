#ifndef AUDIO_SERVICE_H
#define AUDIO_SERVICE_H

#include <stdbool.h>
#include "data/app_configs/app_config.h"
#include "raylib.h"

typedef struct
{
  double start_wall_time;   // GetTime() when playback is started/resumed
  double accumulated_ms;    // Total elapsed ms
  bool is_playing;
  bool is_paused;
  int total_audio_length;
  Music music;
} AudioClock;

void audio_clock_load(AudioClock *clock, AppConfigs *app_configs, const char *audio_path);
void audio_clock_play(AudioClock *clock);
void audio_clock_pause(AudioClock *clock);
void audio_clock_stop(AudioClock *clock);
void audio_clock_seek_ms(AudioClock *clock, double position_ms);
void audio_clock_handle_music_stopped(AudioClock *clock);
void audio_clock_handle_inputs(AudioClock *clock);
float audio_clock_get_time_ms(AudioClock *clock);
void audio_clock_unload(AudioClock *clock);

#endif // AUDIO_SERVICE_H
