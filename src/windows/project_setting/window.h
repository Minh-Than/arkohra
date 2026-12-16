#ifndef WIN_PROJECT_SETTING
#define WIN_PROJECT_SETTING

#include "data/custom_types/dynamic_list.h"
#include "data/fonts/fonts_service.h"
#include "raylib.h"
#include "data/app_configs/app_configs.h"
#include "data/chart_settings/chart_settings.h"
#include "windows/project_setting/general_panel.h"
#include "windows/project_setting/events_panel.h"
#include "windows/project_setting/project_panel.h"

enum ProjTabOption {
  SETTING_PROJECT = 0,
  SETTING_EVENTS  = 1,
  SETTING_GENERAL = 2,
};

typedef struct
{
  bool setting_window_active;
  int  setting_options_active;

  ProjectPanel project_panel;
  EventsPanel events_panel;
  GeneralSettingPanel gen_set_panel;

  Shader sdf_shader;
  List font_fallbacks;
} ProjSettingData;

ProjSettingData proj_setting_init(int glsl, CachedFontProbes *font_probes);
void proj_setting_draw(WindowInst* window_inst, ProjSettingData *data,
                       List *timing_groups, CachedFontProbes *font_probes, bool is_chart_initiailzed);
void proj_setting_unload(ProjSettingData *proj_setting);
void proj_setting_reload_font(ProjSettingData *proj_setting, CachedFontProbes *font_probes);
void proj_setting_load_configs(ProjSettingData *proj_set_data, const AppConfigs *app_configs);
void proj_setting_commit_configs(ProjSettingData *proj_set_data, AppConfigs *app_configs);
void proj_setting_apply_chart(ProjSettingData *project_setting, ChartSettings *chart_settings, CachedFontProbes *font_probes);

#endif // WIN_PROJECT_SETTING
