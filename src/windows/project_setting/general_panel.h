#ifndef GENERAL_SETTING_PANEL_H
#define GENERAL_SETTING_PANEL_H

#include "data/app_configs/app_configs.h"
#include "data/custom_types/dynamic_list.h"
#include "raylib.h"
#include "windows/rgui_input_data.h"
#include "windows/window_inst.h"

typedef enum {
  GS_CHANGED_SCROLL_SPEED  = 1 << 0,
  GS_CHANGED_SCREEN_WIDTH  = 1 << 1,
  GS_CHANGED_SCREEN_RATIO  = 1 << 2,
  GS_CHANGED_COLORBLIND    = 1 << 3,
  GS_CHANGED_MUSIC_VOLUME  = 1 << 4,
  GS_CHANGED_EFFECT_VOLUME = 1 << 5,
  GS_CHANGED_FRAMERATE     = 1 << 6,
  GS_CHANGED_SHOW_FPS      = 1 << 7,
  GS_CHANGED_VSYNC         = 1 << 8,
  GS_CHANGED_HIGHDPI       = 1 << 9,
  GS_CHANGED_KOHRA_SPEED   = 1 << 10,
  GS_CHANGED_KOHRA_SCALE   = 1 << 11,
} GeneralSettingChange;

typedef struct {
  // Gameplay
  RguiFloatInput scroll_speed;
  RguiSelectInput aspect_ratio;
  RguiIntInput screen_width;
  bool colorblind;

  // Audio
  RguiFloatInput music_volume;
  RguiFloatInput effect_volume;

  // Display
  RguiIntInput framerate;
  bool show_framerate, vsync, highdpi;

  // Kohra
  RguiRawFloatInput kohra_speed, kohra_scale;

  Rectangle scroll_rect;
  Vector2 scroll;

  unsigned int changes;
} GeneralSettingPanel;

GeneralSettingPanel general_setting_panel_init();
void general_setting_panel_draw(WindowInst* window_inst, GeneralSettingPanel *gen_set_panel,
                                Shader sdf_shader, List *font_fallbacks);
void general_setting_panel_load_values(GeneralSettingPanel *gen_set_panel, const AppConfigs *app_configs);
void general_setting_panel_commit_values(GeneralSettingPanel *gen_set_panel, AppConfigs *app_configs);

#endif // GENERAL_SETTING_PANEL_H
