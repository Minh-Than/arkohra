#include <math.h>
#include "data/chart_settings/chart_settings.h"
#include "app_services.h"
#include "gameplay/arc_formula.h"
#include "gameplay/camera/camera_service.h"
#include "windows/command_palette/window.h"
#include "windows/project_setting/window.h"

AppServices app_services_init(int glsl, CachedFontProbes *font_probes)
{
  AppServices app_services = { 0 };
  app_services.track_service    = track_service_init (glsl);
  app_services.notes_service    = notes_service_init (glsl);
  app_services.hud_service      = hud_service_init   (glsl, font_probes);
  app_services.window_service   = window_service_init(glsl, font_probes);
  app_services.selection_service = selection_service_init();

  return app_services;
}

void app_services_load_configs(AppServices *app_services, const AppConfigs *app_configs)
{
  notes_service_load_configs (&app_services->notes_service , app_configs);
  hud_service_load_configs   (&app_services->hud_service   , app_configs);
  window_service_load_configs(&app_services->window_service, app_configs);
}

void app_services_apply_configs(AppServices *app_services, AppConfigs *app_configs, RenderContext *render_ctx, ChartReader *chart_reader)
{
  if(app_configs->colorblind != app_services->notes_service.colorblind)
    app_services->notes_service.colorblind = app_configs->colorblind;
  if (app_configs->screen_ratio != app_services->hud_service.playfield_ratio)
    app_services->hud_service.playfield_ratio = app_configs->screen_ratio;
  if(chart_reader->initialized)
  {
    ChartSettings *chart_settings = &render_ctx->chart_settings;
    if(fabsf(app_configs->scroll_speed - chart_settings->scroll_speed) > 1e-6)
    {
      chart_settings->scroll_speed = app_configs->scroll_speed;
      chart_reader->low_z_clip     = z_to_floor_position(   9.0, chart_settings->base_bpm, chart_settings->scroll_speed);
      chart_reader->high_z_clip    = z_to_floor_position(-100.0, chart_settings->base_bpm, chart_settings->scroll_speed);
    }
  }
  if (IsMusicValid(render_ctx->audio_clock.music) && app_configs->should_apply_music_volume)
  {
    SetMusicVolume(render_ctx->audio_clock.music, app_configs->music_volume);
    app_configs->should_apply_music_volume = false;
  }
  if(app_configs->should_recalibrate_camera)
  {
    SetWindowSize(GetScreenWidth(), (int)aspect_ratio_get_height((float)GetScreenWidth(), app_configs->screen_ratio));
    recalibrate_camera(&render_ctx->camera);
    app_configs->should_recalibrate_camera = false;
  }
  if(app_configs->should_apply_screen_scale)
  {
    SetWindowSize(app_configs->screen_width, (int)aspect_ratio_get_height((float)app_configs->screen_width, app_configs->screen_ratio));
    recalibrate_camera(&render_ctx->camera);
    app_configs->should_apply_screen_scale = false;
  }
  if(app_configs->should_apply_cap_framerate)
  {
    SetTargetFPS(app_configs->framerate);
    app_configs->should_apply_cap_framerate = false;
  }
}

void app_services_commit_configs(AppServices *app_services, AppConfigs *app_configs)
{
  window_service_commit_configs(&app_services->window_service, app_configs);
}

void app_services_apply_chart(AppServices *app_services, ChartSettings *chart_settings, CachedFontProbes *font_probes)
{
  track_service_apply_chart(&app_services->track_service, chart_settings);
  notes_service_apply_chart(&app_services->notes_service, chart_settings);
  hud_service_apply_chart  (&app_services->hud_service  , chart_settings, font_probes);

  ProjSettingData *project_setting = (ProjSettingData *)app_services->window_service.project_setting.data;
  proj_setting_apply_chart(project_setting, chart_settings, font_probes);
}

// Gameplay scene in order (bottom -> top): Base track -> Notes -> Sky Input/Label -> HUD
// NOTE: This is running under a render texture
void app_services_render_gameplay_scene(AppServices *app_services, RenderContext *render_ctx, ChartReader *chart_reader)
{
  track_service_render_base_track(&app_services->track_service, render_ctx, &chart_reader->render_lists);
  notes_service_render(&app_services->notes_service, render_ctx, chart_reader, &app_services->selection_service.raycast_results);
  track_service_render_sky_input(&app_services->track_service, render_ctx, &chart_reader->render_lists);
  hud_service_render(&app_services->hud_service, render_ctx);
}

// Window in order (bottom -> top): Project setting -> command palette
void app_services_render_windows(AppServices *app_services, ChartReader *chart_reader, CachedFontProbes *font_probes)
{
  ProjSettingData *proj_set_data = (ProjSettingData *)app_services->window_service.project_setting.data;
  CmdPltData *cmd_plt_data = (CmdPltData *)app_services->window_service.command_palette.data;
  proj_setting_draw(&app_services->window_service.project_setting, proj_set_data,
                    &chart_reader->timing_groups, font_probes, chart_reader->initialized);
  cmd_palette_draw (&app_services->window_service.command_palette, cmd_plt_data);
}

void app_services_unload(AppServices *app_services)
{
  track_service_unload(&app_services->track_service);
  notes_service_unload(&app_services->notes_service);
  hud_service_unload(&app_services->hud_service);
  windows_service_unload(&app_services->window_service);
  selection_service_unload(&app_services->selection_service);
}
