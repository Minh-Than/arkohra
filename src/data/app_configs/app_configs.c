#include "constants.h"
#include "raylib.h"
#include "raymath.h"
#include "resource_util.h"
#include "data/app_configs/aspect_ratio.h"
#include "gameplay/arc_formula.h"
#include "gameplay/camera/camera_service.h"
#include "app_configs.h"
#include "app_configs_services.h"

AppConfigs app_configs_init()
{
  AppConfigs configs = { 0 };
  rini_data rini_d = fetch_rini_config();
  
  if (!rini_key_exists(&rini_d, "screen_width"))   rini_set_value     (&rini_d, "screen_width", BASE_APP_WINDOW_WIDTH, "Screen width (960 - 3480px)");
  if (!rini_key_exists(&rini_d, "screen_ratio"))   rini_set_value     (&rini_d, "screen_ratio"  ,     0, "Window aspect ratio");
  if (!rini_key_exists(&rini_d, "framerate"))      rini_set_value     (&rini_d, "framerate"     ,    60, "Capped framerate");
  if (!rini_key_exists(&rini_d, "scroll_speed"))   rini_set_float     (&rini_d, "scroll_speed"  ,  3.0f, "Chart speed (0.01 - 10.0)");
  if (!rini_key_exists(&rini_d, "music_volume"))   rini_set_float     (&rini_d, "music_volume"  ,  1.0f, "Chart music volume (0.0 - 1.0)");
  if (!rini_key_exists(&rini_d, "hit_volume"))     rini_set_float     (&rini_d, "hit_volume"    ,  0.2f, "Notes' sound effect volume (0.0 - 1.0)");
  if (!rini_key_exists(&rini_d, "ffmpeg_path"))    rini_set_value_text(&rini_d, "ffmpeg_path"   ,    "", "FFMPEG Executable Path");
  if (!rini_key_exists(&rini_d, "recent_project")) rini_set_value_text(&rini_d, "recent_project",    "", "Most recent chart path");
  if (!rini_key_exists(&rini_d, "colorblind"))     rini_set_value     (&rini_d, "colorblind"    ,     0, "Is colorblind");
  if (!rini_key_exists(&rini_d, "show_framerate")) rini_set_value     (&rini_d, "show_framerate",     0, "Show framerate");
  if (!rini_key_exists(&rini_d, "vsync"))          rini_set_value     (&rini_d, "vsync"         ,     0, "Start with VSYNC");
  if (!rini_key_exists(&rini_d, "highdpi"))        rini_set_value     (&rini_d, "highdpi"       ,     1, "Start with high DPI");
  if (!rini_key_exists(&rini_d, "kohra_speed"))    rini_set_float     (&rini_d, "kohra_speed"   , 25.0f, "kohra speed");
  if (!rini_key_exists(&rini_d, "kohra_scale"))    rini_set_float     (&rini_d, "kohra_scale"   ,  1.0f, "kohra scale");

  configs.screen_width   =   (int)Clamp(rini_get_value_fallback(rini_d, "screen_width", BASE_APP_WINDOW_WIDTH), MINIMUM_SCREEN_WIDTH, MAXIMUM_SCREEN_WIDTH);
  configs.framerate      =   (int)Clamp(rini_get_value_fallback(rini_d, "framerate"     ,    60), MINIMUM_FRAMERATE, MAXIMUM_FRAMERATE);
  configs.scroll_speed   =        Clamp(rini_get_float_fallback(rini_d, "scroll_speed"  ,  3.0f), MINIMUM_SCROLL_SPEED, MAXIMUM_SCROLL_SPEED);
  configs.music_volume   =        Clamp(rini_get_float_fallback(rini_d, "music_volume"  ,  1.0f), MINIMUM_AUDIO_VOLUME, MAXIMUM_AUDIO_VOLUME);
  configs.hit_volume     =        Clamp(rini_get_float_fallback(rini_d, "hit_volume"    ,  0.2f), MINIMUM_AUDIO_VOLUME, MAXIMUM_AUDIO_VOLUME);
  configs.colorblind     =        (bool)rini_get_value_fallback(rini_d, "colorblind"    ,     0);
  configs.show_framerate =        (bool)rini_get_value_fallback(rini_d, "show_framerate",     0);
  configs.vsync          =        (bool)rini_get_value_fallback(rini_d, "vsync"         ,     0);
  configs.highdpi        =        (bool)rini_get_value_fallback(rini_d, "highdpi"       ,     1);
  configs.kohra_speed    =        Clamp(rini_get_float_fallback(rini_d, "kohra_speed"   , 25.0f), MINIMUM_KOHRA_SPEED, MAXIMUM_KOHRA_SPEED);
  configs.kohra_scale    =        Clamp(rini_get_float_fallback(rini_d, "kohra_scale"   ,  1.0f), MINIMUM_KOHRA_SCALE, MAXIMUM_KOHRA_SCALE);
  configs.screen_ratio   = (AspectRatio)rini_get_value_fallback(rini_d, "screen_ratio", 0);
  if (!aspect_ratio_is_valid(configs.screen_ratio)) configs.screen_ratio = ASPECT_16_9;

  text_copy_bounded(configs.ffmpeg_path   , sizeof(configs.ffmpeg_path)   , rini_get_value_text_fallback(rini_d, "ffmpeg_path"   , ""));
  text_copy_bounded(configs.recent_project, sizeof(configs.recent_project), rini_get_value_text_fallback(rini_d, "recent_project", ""));

  rini_unload(&rini_d);
  app_configs_write_to_file(&configs);

  configs.should_apply_screen_scale = true;
  configs.should_apply_cap_framerate = true;
  configs.should_apply_music_volume = true;

  return configs;
}

void app_configs_apply_values(AppConfigs *app_configs,
                              NotesService *notes_service,
                              HudService *hud_service,
                              ChartReader *chart_reader,
                              ChartSettings *chart_settings,
                              AudioClock *gameplay_audio,
                              Camera *gameplay_camera)
{
  if(app_configs->colorblind != notes_service->colorblind)
    notes_service->colorblind = app_configs->colorblind;
  if (app_configs->screen_ratio != hud_service->playfield_ratio)
    hud_service->playfield_ratio = app_configs->screen_ratio;
  if(chart_reader->initialized)
  {
    if(fabsf(app_configs->scroll_speed - chart_settings->scroll_speed) > 1e-6)
    {
      chart_settings->scroll_speed = app_configs->scroll_speed;
      chart_reader->low_z_clip     = z_to_floor_position(   9.0, chart_settings->base_bpm, chart_settings->scroll_speed);
      chart_reader->high_z_clip    = z_to_floor_position(-100.0, chart_settings->base_bpm, chart_settings->scroll_speed);
    }
  }
  if (IsMusicValid(gameplay_audio->music) && app_configs->should_apply_music_volume)
  {
    SetMusicVolume(gameplay_audio->music, app_configs->music_volume);
    app_configs->should_apply_music_volume = false;
  }
  if(app_configs->should_recalibrate_camera)
  {
    SetWindowSize(GetScreenWidth(), (int)aspect_ratio_get_height((float)GetScreenWidth(), app_configs->screen_ratio));
    recalibrate_camera(gameplay_camera);
    app_configs->should_recalibrate_camera = false;
  }
  if(app_configs->should_apply_screen_scale)
  {
    SetWindowSize(app_configs->screen_width, (int)aspect_ratio_get_height((float)app_configs->screen_width, app_configs->screen_ratio));
    recalibrate_camera(gameplay_camera);
    app_configs->should_apply_screen_scale = false;
  }
  if(app_configs->should_apply_cap_framerate)
  {
    SetTargetFPS(app_configs->framerate);
    app_configs->should_apply_cap_framerate = false;
  }
}

void app_configs_handle_inputs(AppConfigs *app_configs, WindowService *window_service)
{
  // Reload config.ini
  if ((IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER)) &&
      (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) &&
      IsKeyPressed(KEY_R))
  {
    bool kohra = app_configs->kohra;
    *app_configs = app_configs_init();
    app_configs->kohra = kohra;
    app_configs->should_apply_music_volume  = true;
    app_configs->should_apply_cap_framerate = true;
    app_configs->should_apply_screen_scale  = true;

    window_service_load_configs(window_service, app_configs);
    release_free_memory();
  }

  // KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA
  if ((IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER)) &&
      (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) &&
      IsKeyPressed(KEY_K))
    app_configs->kohra = !app_configs->kohra;
  // KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA
}

void app_configs_write_to_file(AppConfigs *app_configs)
{
  rini_data rini_d = fetch_rini_config();
  rini_set_value     (&rini_d, "screen_ratio"  , app_configs->screen_ratio       , rini_get_value_description(rini_d, "screen_ratio"));
  rini_set_value     (&rini_d, "framerate"     , app_configs->framerate          , rini_get_value_description(rini_d, "framerate"));
  rini_set_float     (&rini_d, "scroll_speed"  , app_configs->scroll_speed       , rini_get_value_description(rini_d, "scroll_speed"));
  rini_set_value     (&rini_d, "screen_width"  , app_configs->screen_width       , rini_get_value_description(rini_d, "screen_width"));
  rini_set_float     (&rini_d, "music_volume"  , app_configs->music_volume       , rini_get_value_description(rini_d, "music_volume"));
  rini_set_float     (&rini_d, "hit_volume"    , app_configs->hit_volume         , rini_get_value_description(rini_d, "hit_volume"));
  rini_set_value_text(&rini_d, "ffmpeg_path"   , app_configs->ffmpeg_path        , rini_get_value_description(rini_d, "ffmpeg_path"));
  rini_set_value_text(&rini_d, "recent_project", app_configs->recent_project     , rini_get_value_description(rini_d, "recent_project"));
  rini_set_value     (&rini_d, "colorblind"    , (int)app_configs->colorblind    , rini_get_value_description(rini_d, "colorblind"));
  rini_set_value     (&rini_d, "show_framerate", (int)app_configs->show_framerate, rini_get_value_description(rini_d, "show_framerate"));
  rini_set_value     (&rini_d, "vsync"         , (int)app_configs->vsync         , rini_get_value_description(rini_d, "vsync"));
  rini_set_value     (&rini_d, "highdpi"       , (int)app_configs->highdpi       , rini_get_value_description(rini_d, "highdpi"));
  rini_set_float     (&rini_d, "kohra_speed"   , app_configs->kohra_speed        , rini_get_value_description(rini_d, "kohra_speed"));
  rini_set_float     (&rini_d, "kohra_scale"   , app_configs->kohra_scale        , rini_get_value_description(rini_d, "kohra_scale"));

  char app_dir [MAXPATHLEN];
  char ini_path[MAXPATHLEN];
  if (get_appdata_path("arkohra", app_dir, MAXPATHLEN) != 0) return;

  if (!dir_exists(app_dir)) {
    printf("Creating directory: %s\n", app_dir);
    if (MKDIR(app_dir) != 0) {
      printf("ERROR: Failed to create directory: %s\n", app_dir);
      return;
    }
  }

  snprintf(ini_path, MAXPATHLEN, "%s/config.ini", app_dir);
  rini_save(rini_d, ini_path);
  rini_unload(&rini_d);
}
