#include "raylib.h"
#include "raymath.h"
#include "audio_service.h"

void audio_clock_load(AudioClock *clock, AppConfigs *app_configs, const char *audio_path)
{
  if (IsMusicValid(clock->music)) audio_clock_unload(clock);

  clock->music = LoadMusicStream(audio_path);
  clock->music.looping = false;
  SetMusicPan(clock->music, 0.0f);
  SetMusicVolume(clock->music, app_configs->music_volume);
  
  clock->total_audio_length = IsMusicValid(clock->music) 
                              ? (int)roundf(GetMusicTimeLength(clock->music) * 1000.0f)
                              : 0;
  clock->accumulated_ms = 0.0;
  clock->start_wall_time = GetTime();
  clock->is_playing = false;
  clock->is_paused = false;
}

void audio_clock_play(AudioClock *clock)
{
  if (!IsMusicValid(clock->music) || clock->is_playing) return;
  if (clock->total_audio_length > 0 &&
      clock->accumulated_ms >= clock->total_audio_length) return;

  if (clock->is_paused) ResumeMusicStream(clock->music);
  else
  {
    PlayMusicStream(clock->music);

    if (clock->accumulated_ms > 0.0)
      SeekMusicStream(clock->music, (float)(clock->accumulated_ms / 1000.0));
  }

  clock->is_playing = true;
  clock->is_paused  = false;
  clock->start_wall_time = GetTime();
}

void audio_clock_pause(AudioClock *clock)
{
  if (!clock->is_playing) return;
  PauseMusicStream(clock->music);

  clock->accumulated_ms += (GetTime() - clock->start_wall_time) * 1000.0;
  if (clock->total_audio_length > 0)
    clock->accumulated_ms = fmin(clock->accumulated_ms, clock->total_audio_length);

  clock->is_playing = false;
  clock->is_paused  = true;
}

void audio_clock_stop(AudioClock *clock)
{
  if (IsMusicValid(clock->music))
    StopMusicStream(clock->music);

  clock->accumulated_ms = 0.0;
  clock->start_wall_time = GetTime();
  clock->is_playing = false;
  clock->is_paused  = false;
}

void audio_clock_handle_music_stopped(AudioClock *clock)
{
  if (!clock->is_playing) return;

  clock->accumulated_ms = clock->total_audio_length;
  clock->is_playing = false;
  clock->is_paused  = false;
}

void audio_clock_handle_inputs(AudioClock *clock)
{
  if (!IsMusicValid(clock->music)) return;

  UpdateMusicStream(clock->music);

  if (!IsMusicStreamPlaying(clock->music) && clock->is_playing)
    audio_clock_handle_music_stopped(clock);

  if ((IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) && IsKeyPressed(KEY_Q))
  {
    audio_clock_stop(clock);
  }
  else if (IsKeyPressed(KEY_Q))
  {
    if (clock->is_playing) audio_clock_pause(clock);
    else                   audio_clock_play(clock);
  }
}

void audio_clock_seek_ms(AudioClock *clock, double position_ms)
{
  if (!IsMusicValid(clock->music)) return;

  position_ms = Clamp(position_ms, 0.0, (double)clock->total_audio_length);
  clock->accumulated_ms = position_ms;

  if (clock->is_playing || clock->is_paused) SeekMusicStream(clock->music, (float)(position_ms / 1000.0));
  if (clock->is_playing) clock->start_wall_time = GetTime();
}

float audio_clock_get_time_ms(AudioClock *clock)
{
  if (!clock->is_playing) return clock->accumulated_ms;

  double t = clock->accumulated_ms + (GetTime() - clock->start_wall_time) * 1000.0;
  if (clock->total_audio_length > 0) t = fmin(t, (double)clock->total_audio_length);
  return (float)t;
}

void audio_clock_unload(AudioClock *clock)
{
  if(IsMusicValid(clock->music)) UnloadMusicStream(clock->music);

  clock->music = (Music){ 0 };
  clock->total_audio_length = 0;
  clock->accumulated_ms = 0.0;
  clock->start_wall_time = GetTime();
  clock->is_playing = false;
  clock->is_paused  = false;
}
