#include <stdlib.h>
#include "raylib.h"
#include "constants.h"
#include "window_services.h"
#include "windows/command_palette/window.h"
#include "windows/project_setting/window.h"
#include "windows/window_inst.h"

WindowService window_service_init(int glsl, CachedFontProbes *font_probes)
{
  // Command Palette
  WindowInst command_palette   = window_inst_init(WINDOW_COMMAND_PALETTE,
                                                  (GetScreenWidth() - CMD_PLT_SIZE_X) / 2, CMD_PLT_Y,
                                                  CMD_PLT_SIZE_X, CMD_PLT_SIZE_Y);
  CmdPltData *cmd_palette_data = (CmdPltData *)malloc(sizeof(CmdPltData));
  *cmd_palette_data            = cmd_palette_init();
  command_palette.data         = cmd_palette_data;

  // Project Settings
  WindowInst project_setting         = window_inst_init(WINDOW_PROJECT_SETTING,
                                                        (GetScreenWidth() - PROJ_SET_SIZE_X) / 2, (GetScreenHeight() - PROJ_SET_SIZE_Y) / 2,
                                                        PROJ_SET_SIZE_X, PROJ_SET_SIZE_Y);
  ProjSettingData *proj_setting_data = (ProjSettingData *)malloc(sizeof(ProjSettingData));
  *proj_setting_data                 = proj_setting_init(glsl, font_probes);
  project_setting.data               = proj_setting_data;

  WindowService service = {
    .command_palette = command_palette,
    .project_setting = project_setting
  };

  return service;
}

void window_service_load_configs(WindowService *window_service, const AppConfigs* app_configs)
{
  ProjSettingData *proj_set_data = (ProjSettingData *)window_service->project_setting.data;
  proj_setting_load_configs(proj_set_data, app_configs);
}

void window_service_commit_configs(WindowService *window_service, AppConfigs* app_configs)
{
  ProjSettingData *proj_set_data = (ProjSettingData *)window_service->project_setting.data;
  proj_setting_commit_configs(proj_set_data, app_configs);
}

void window_service_handle_inputs(WindowService *window_service)
{
  if ((IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER)) &&
      (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) &&
      IsKeyPressed(KEY_P))
    window_inst_toggle(&window_service->command_palette);

  if ((IsKeyPressed(KEY_ESCAPE) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                                    !window_inst_bounded_cursor(&window_service->command_palette)) &&
        window_service->command_palette.is_visible)
     )
    window_inst_close(&window_service->command_palette);

  if ((IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER)) &&
      IsKeyPressed(KEY_COMMA))
  {
    window_inst_close(&window_service->command_palette);
    window_inst_toggle(&window_service->project_setting);
  }
}

void window_service_window_check_oob(WindowService *window_services)
{
  if (!IsWindowResized()) return;
  window_inst_oob_reposition(&window_services->project_setting);
}

void windows_service_unload(WindowService *window_services)
{
  window_inst_unload(&window_services->command_palette);

  ProjSettingData *proj_setting_data = (ProjSettingData *)window_services->project_setting.data;
  proj_setting_unload(proj_setting_data);
  window_inst_unload(&window_services->project_setting);
}
