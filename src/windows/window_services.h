#ifndef WINDOW_SERVICES_H
#define WINDOW_SERVICES_H

#include "data/app_configs/app_configs.h"
#include "data/fonts/fonts_service.h"
#include "window_inst.h"

typedef struct
{
  WindowInst command_palette;
  WindowInst project_setting;
} WindowService;

WindowService window_service_init(int glsl, CachedFontProbes *font_probes);
void window_service_load_configs(WindowService *window_service, const AppConfigs* app_configs);
void window_service_commit_configs(WindowService *window_service, AppConfigs* app_configs);
void window_service_handle_inputs(WindowService *window_service);
void window_service_window_check_oob(WindowService *window_service);
void windows_service_unload(WindowService *window_service);

#endif // WINDOW_SERVICES_H
