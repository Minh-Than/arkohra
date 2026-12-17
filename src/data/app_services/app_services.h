#ifndef APP_SERVICES_H
#define APP_SERVICES_H

#include "data/app_configs/app_configs.h"
#include "data/chart_settings/chart_settings.h"
#include "data/fonts/fonts_service.h"
#include "data/selection/selection_service.h"
#include "gameplay/chart_reader.h"
#include "render/hud/hud_services.h"
#include "render/notes/notes_service.h"
#include "render/render_service.h"
#include "render/track/track_service.h"
#include "windows/window_services.h"

typedef struct
{
  HudService       hud_service;
  TrackService     track_service;
  NotesService     notes_service;
  WindowService    window_service;
  SelectionService selection_service;
} AppServices;

AppServices app_services_init(int glsl, CachedFontProbes *font_probes);
void app_services_load_configs(AppServices *app_services, const AppConfigs *app_configs);
void app_services_apply_configs(AppServices *app_services, AppConfigs *app_configs, RenderContext *render_ctx, ChartReader *chart_reader);
void app_services_commit_configs(AppServices *app_services, AppConfigs *app_configs);
void app_services_apply_chart(AppServices *app_services, ChartSettings *chart_settings, CachedFontProbes *font_probes);
void app_services_render_gameplay_scene(AppServices *app_services, RenderContext *render_ctx, ChartReader *chart_reader);
void app_services_render_windows(AppServices *app_services, ChartReader *chart_reader, CachedFontProbes *font_probes);
void app_services_unload(AppServices *app_services);

#endif // APP_SERVICES_H
