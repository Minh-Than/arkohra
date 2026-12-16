#ifndef APP_CONFIGS_SERVICES_H
#define APP_CONFIGS_SERVICES_H

#include "data/app_configs/app_configs.h"
#include "data/chart_settings/chart_settings.h"
#include "gameplay/audio_service.h"
#include "gameplay/chart_reader.h"
#include "raylib.h"
#include "render/hud/hud_services.h"
#include "render/notes/notes_service.h"
#include "windows/window_services.h"

void app_configs_apply_values(AppConfigs *app_configs,
                              NotesService *notes_service,
                              HudService *hud_service,
                              ChartReader *chart_reader,
                              ChartSettings *chart_settings,
                              AudioClock *gameplay_audio,
                              Camera *gameplay_camera);
void app_configs_handle_inputs(AppConfigs *app_configs, WindowService *window_service);

#endif // APP_CONFIGS_SERVICES_H
