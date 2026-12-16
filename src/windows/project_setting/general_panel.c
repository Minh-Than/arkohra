#include "constants.h"
#include "libraries/raygui.h"
#include "data/app_configs/app_configs.h"
#include "raymath.h"
#include "windows/rgui_input_data.h"
#include "general_panel.h"

GeneralSettingPanel general_setting_panel_init()
{
  GeneralSettingPanel data = { 0 };
  data.scroll = Vector2Zero();
  data.scroll_rect = (Rectangle){ 0, 0 };

  data.scroll_speed  = rgui_floatinput_init(0.0f, PROJ_FLOAT_DECIMALS);
  data.screen_width  = rgui_intinput_init(0);
  data.framerate     = rgui_intinput_init(60);
  data.aspect_ratio  = rgui_selectinput_init("16 : 9;20 : 9;18 : 9;4 : 3;3 : 2", 0);

  data.kohra_speed   = rgui_rawfloatinput_init(0.0f);
  data.kohra_scale   = rgui_rawfloatinput_init(1.0f);

  data.music_volume  = rgui_floatinput_init(1.0f, PROJ_FLOAT_DECIMALS);
  data.effect_volume = rgui_floatinput_init(0.0f, PROJ_FLOAT_DECIMALS);

  return data;
}

void general_setting_panel_draw(WindowInst* window_inst, GeneralSettingPanel *gen_set_panel,
                                Shader sdf_shader, List *font_fallbacks)
{
  int content_x = window_inst->x + 8;
  int toggle_y  = (int)window_inst->y + 32;
  int scroll_y  = toggle_y + 32;
  int scroll_w  = (int)window_inst->width  - 16;
  int scroll_h  = (int)window_inst->height - (scroll_y - (int)window_inst->y) - 8;

  BeginShaderMode(sdf_shader);

  int gameplay_panel_h = 168;
  int audio_panel_h = 78;
  int display_panel_h = 179;
  int kohra_panel_h = 78;

  int input_field_h = 24;
  int input_field_gap = 30;
  int total_content_h = gameplay_panel_h +audio_panel_h + display_panel_h + kohra_panel_h + 12*4 + 8;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wc++11-narrowing"
  GuiScrollPanel((Rectangle){content_x, scroll_y, scroll_w, scroll_h},
                 NULL, (Rectangle){0, 0, scroll_w, total_content_h},
                 &gen_set_panel->scroll, &gen_set_panel->scroll_rect);

  int label_xs = 96;
  BeginScissorMode(gen_set_panel->scroll_rect.x, gen_set_panel->scroll_rect.y, gen_set_panel->scroll_rect.width + 8, gen_set_panel->scroll_rect.height);

  int scroll_padding = (int)gen_set_panel->scroll_rect.height >= total_content_h ? 16 : 28;

  // Audio
  int audio_panel_x = content_x + 8    + (int)gen_set_panel->scroll.x;
  int audio_panel_y = scroll_y  + 12*2 + (int)gen_set_panel->scroll.y + gameplay_panel_h;
  int audio_panel_w = scroll_w  - scroll_padding;
  GuiGroupBox ((Rectangle){audio_panel_x, audio_panel_y, audio_panel_w, audio_panel_h}, "[ AUDIO ]");

  int audio_field_x = audio_panel_x + 8;
  int audio_field_y = audio_panel_y + 16;
  int audio_input_x = audio_field_x + label_xs;

  Rectangle audio_label_rect = { audio_field_x, audio_field_y, label_xs, input_field_h };
  Rectangle audio_field_rect = { audio_input_x, audio_field_y, audio_panel_w - 16 - label_xs, input_field_h };

  GuiLabel(audio_label_rect, "Music Volume");
  if(rgui_floatinput_spinner(&gen_set_panel->music_volume, audio_field_rect, PROJ_FLOAT_DECIMALS, MINIMUM_AUDIO_VOLUME, MAXIMUM_AUDIO_VOLUME, 0.1f))
  {
    gen_set_panel->changes |= GS_CHANGED_MUSIC_VOLUME;
  }

  audio_label_rect.y += input_field_gap;
  audio_field_rect.y += input_field_gap;
  GuiLabel(audio_label_rect, "Effect Volume");
  if(rgui_floatinput_spinner(&gen_set_panel->effect_volume, audio_field_rect, PROJ_FLOAT_DECIMALS, MINIMUM_AUDIO_VOLUME, MAXIMUM_AUDIO_VOLUME, 0.1f))
  {
    gen_set_panel->changes |= GS_CHANGED_EFFECT_VOLUME;
  }

  // Gameplay
  // WARNING: the dropdown area are treated in rendering the same way, meaning anything drawn after WILL BE DRAWN ON TOP OF IT
  int gameplay_panel_x = content_x + 8    + (int)gen_set_panel->scroll.x;
  int gameplay_panel_y = scroll_y  + 12*1 + (int)gen_set_panel->scroll.y;
  int gameplay_panel_w = scroll_w  - scroll_padding;
  GuiGroupBox ((Rectangle){gameplay_panel_x, gameplay_panel_y, gameplay_panel_w, gameplay_panel_h}, "[ GAMEPLAY ]");

  int gameplay_field_x = gameplay_panel_x + 8;
  int gameplay_field_y = gameplay_panel_y + 16;
  int gameplay_input_x = gameplay_field_x + label_xs;

  Rectangle gameplay_label_rect = { gameplay_field_x, gameplay_field_y, label_xs, input_field_h };
  Rectangle gameplay_field_rect = { gameplay_input_x, gameplay_field_y, gameplay_panel_w - 16 - label_xs, input_field_h };

  GuiLabel(gameplay_label_rect, "Chart Speed");
  if(rgui_floatinput_spinner(&gen_set_panel->scroll_speed, gameplay_field_rect, PROJ_FLOAT_DECIMALS, MINIMUM_SCROLL_SPEED, MAXIMUM_SCROLL_SPEED, 0.1f))
  {
    gen_set_panel->changes |= GS_CHANGED_SCROLL_SPEED;
  }
  gameplay_label_rect.y += 20;
  gameplay_field_rect.y += 20;
  GuiLabel(gameplay_field_rect, TextFormat("Allowed input range: %.2f - %.2f", MINIMUM_SCROLL_SPEED, MAXIMUM_SCROLL_SPEED));
  gameplay_label_rect.y -= 5;
  gameplay_field_rect.y -= 5;

  gameplay_label_rect.y += input_field_gap*2;
  gameplay_field_rect.y += input_field_gap*2;
  GuiLabel(gameplay_label_rect, "Screen Width (px)");
  if(rgui_intinput_textbox(&gen_set_panel->screen_width, gameplay_field_rect, MINIMUM_SCREEN_WIDTH, MAXIMUM_SCREEN_WIDTH))
  {
    gen_set_panel->changes |= GS_CHANGED_SCREEN_WIDTH;
  }
  gameplay_label_rect.y += 20;
  gameplay_field_rect.y += 20;
  GuiLabel(gameplay_field_rect, TextFormat("Allowed input range: %d - %d", MINIMUM_SCREEN_WIDTH, MAXIMUM_SCREEN_WIDTH));
  gameplay_label_rect.y -= 5;
  gameplay_field_rect.y -= 5;

  gameplay_label_rect.y += input_field_gap;
  gameplay_field_rect.y += input_field_gap;
  if(GuiCheckBox((Rectangle){ gameplay_field_x, gameplay_label_rect.y, input_field_h, input_field_h},
              "Use Colorblind Arc Colors", &gen_set_panel->colorblind))
  {
    gen_set_panel->changes |= GS_CHANGED_COLORBLIND;
  }

  gameplay_label_rect.y -= input_field_gap*2 + 15;
  gameplay_field_rect.y -= input_field_gap*2 + 15;
  GuiLabel(gameplay_label_rect, "Aspect Ratio");
  if (rgui_selectinput_dropdown(&gen_set_panel->aspect_ratio, gameplay_field_rect))
  {
    gen_set_panel->changes |= GS_CHANGED_SCREEN_RATIO;
  }

  gameplay_label_rect.y += input_field_gap*2;
  gameplay_field_rect.y += input_field_gap*2;

  // Display
  int display_panel_x = content_x + 8    + (int)gen_set_panel->scroll.x;
  int display_panel_y = scroll_y  + 12*3 + (int)gen_set_panel->scroll.y + gameplay_panel_h + audio_panel_h;
  int display_panel_w = scroll_w  - scroll_padding;
  GuiGroupBox ((Rectangle){display_panel_x, display_panel_y, display_panel_w, display_panel_h}, "[ DISPLAY ]");

  int display_field_x = display_panel_x + 8;
  int display_field_y = display_panel_y + 16;
  int display_input_x = display_field_x + label_xs;

  Rectangle display_label_rect = { display_field_x, display_field_y, label_xs, input_field_h };
  Rectangle display_field_rect = { display_input_x, display_field_y, display_panel_w - 16 - label_xs, input_field_h };

  GuiLabel(display_label_rect, "Cap Framerate");
  if (rgui_intinput_textbox(&gen_set_panel->framerate, display_field_rect, MINIMUM_FRAMERATE, MAXIMUM_FRAMERATE))
  {
    gen_set_panel->changes |= GS_CHANGED_FRAMERATE;
  }

  display_label_rect.y += 20;
  display_field_rect.y += 20;
  GuiLabel(display_field_rect, TextFormat("Allowed input range: %d - %d", MINIMUM_FRAMERATE, MAXIMUM_FRAMERATE));
  display_label_rect.y -= 5;
  display_field_rect.y -= 5;

  display_label_rect.y += input_field_gap;
  display_field_rect.y += input_field_gap;
  if(GuiCheckBox((Rectangle){ display_field_x, display_label_rect.y, input_field_h, input_field_h},
              "Show Framerate", &gen_set_panel->show_framerate))
  {
    gen_set_panel->changes |= GS_CHANGED_SHOW_FPS;
  }

  display_label_rect.y += input_field_gap;
  display_field_rect.y += input_field_gap;
  if(GuiCheckBox((Rectangle){ display_field_x, display_label_rect.y, input_field_h, input_field_h},
              "VSync *", &gen_set_panel->vsync))
  {
    gen_set_panel->changes |= GS_CHANGED_VSYNC;
  }

  display_label_rect.y += input_field_gap;
  display_field_rect.y += input_field_gap;
  if(GuiCheckBox((Rectangle){ display_field_x, display_label_rect.y, input_field_h, input_field_h},
              "High DPI *", &gen_set_panel->highdpi))
  {
    gen_set_panel->changes |= GS_CHANGED_HIGHDPI;
  }
  display_label_rect.y += input_field_gap;
  display_field_rect.y += input_field_gap;
  Rectangle note_vsync_dpi_rect = display_label_rect;
  note_vsync_dpi_rect.width = scroll_w;
  GuiLabel(note_vsync_dpi_rect, "(*): Requires app restart to take effect.");

  // Display
  int kohra_panel_x = content_x + 8    + (int)gen_set_panel->scroll.x;
  int kohra_panel_y = scroll_y  + 12*4 + (int)gen_set_panel->scroll.y + gameplay_panel_h + audio_panel_h + display_panel_h;
  int kohra_panel_w = scroll_w  - scroll_padding;
  GuiGroupBox ((Rectangle){kohra_panel_x, kohra_panel_y, kohra_panel_w, kohra_panel_h}, "[ KOHRA ]");

  int kohra_field_x = kohra_panel_x + 8;
  int kohra_field_y = kohra_panel_y + 16;
  int kohra_input_x = kohra_field_x + label_xs;

  Rectangle kohra_label_rect = { kohra_field_x, kohra_field_y, label_xs, input_field_h };
  Rectangle kohra_field_rect = { kohra_input_x, kohra_field_y, kohra_panel_w - 16 - label_xs, input_field_h };
#pragma GCC diagnostic pop

  GuiLabel(kohra_label_rect, "Kohra Speed");
  if(GuiSliderBar(kohra_field_rect, NULL, NULL, &gen_set_panel->kohra_speed.value, MINIMUM_KOHRA_SPEED, MAXIMUM_KOHRA_SPEED))
  {
    gen_set_panel->changes |= GS_CHANGED_KOHRA_SPEED;
  }

  kohra_label_rect.y += input_field_gap;
  kohra_field_rect.y += input_field_gap;
  GuiLabel(kohra_label_rect, "Kohra Scale");
  if(GuiSliderBar(kohra_field_rect, NULL, NULL, &gen_set_panel->kohra_scale.value, MINIMUM_KOHRA_SCALE, MAXIMUM_KOHRA_SCALE))
  {
    gen_set_panel->changes |= GS_CHANGED_KOHRA_SCALE;
  }

  EndScissorMode();
  EndShaderMode();
}

void general_setting_panel_load_values(GeneralSettingPanel *gen_set_panel, const AppConfigs *app_configs)
{
  Vector2   scroll = gen_set_panel->scroll;
  Rectangle rect   = gen_set_panel->scroll_rect;

  *gen_set_panel = general_setting_panel_init();

  gen_set_panel->scroll      = scroll;
  gen_set_panel->scroll_rect = rect;

  gen_set_panel->scroll_speed   = rgui_floatinput_init(app_configs->scroll_speed, PROJ_FLOAT_DECIMALS);
  gen_set_panel->screen_width   = rgui_intinput_init(app_configs->screen_width);
  gen_set_panel->framerate      = rgui_intinput_init(app_configs->framerate);
  gen_set_panel->aspect_ratio   = rgui_selectinput_init("16 : 9;20 : 9;18 : 9;4 : 3;3 : 2", app_configs->screen_ratio);
  gen_set_panel->colorblind     = app_configs->colorblind;
  gen_set_panel->show_framerate = app_configs->show_framerate;
  gen_set_panel->vsync          = app_configs->vsync;
  gen_set_panel->highdpi        = app_configs->highdpi;
  gen_set_panel->kohra_speed    = rgui_rawfloatinput_init(app_configs->kohra_speed);
  gen_set_panel->kohra_scale    = rgui_rawfloatinput_init(app_configs->kohra_scale);
  gen_set_panel->music_volume   = rgui_floatinput_init(app_configs->music_volume, PROJ_FLOAT_DECIMALS);
  gen_set_panel->effect_volume  = rgui_floatinput_init(app_configs->hit_volume, PROJ_FLOAT_DECIMALS);
  gen_set_panel->changes        = 0;
}

void general_setting_panel_commit_values(GeneralSettingPanel *gen_set_panel, AppConfigs *app_configs)
{
  if (gen_set_panel->changes & GS_CHANGED_SCROLL_SPEED)
    app_configs->scroll_speed = gen_set_panel->scroll_speed.value;

  if (gen_set_panel->changes & GS_CHANGED_SCREEN_WIDTH)
  {
    app_configs->screen_width = gen_set_panel->screen_width.value;
    app_configs->should_apply_screen_scale = true;
  }
  if (gen_set_panel->changes & GS_CHANGED_SCREEN_RATIO)
  {
    app_configs->screen_ratio = (AspectRatio)gen_set_panel->aspect_ratio.option;
    app_configs->should_recalibrate_camera = true;
  }
  if (gen_set_panel->changes & GS_CHANGED_COLORBLIND)
    app_configs->colorblind = gen_set_panel->colorblind;

  if (gen_set_panel->changes & GS_CHANGED_MUSIC_VOLUME)
  {
    app_configs->music_volume = gen_set_panel->music_volume.value;
    app_configs->should_apply_music_volume = true;
  }
  if (gen_set_panel->changes & GS_CHANGED_EFFECT_VOLUME)
    app_configs->hit_volume = gen_set_panel->effect_volume.value;

  if (gen_set_panel->changes & GS_CHANGED_FRAMERATE)
  {
    app_configs->framerate = gen_set_panel->framerate.value;
    app_configs->should_apply_cap_framerate = true;
  }
  if (gen_set_panel->changes & GS_CHANGED_SHOW_FPS)    app_configs->show_framerate = gen_set_panel->show_framerate;
  if (gen_set_panel->changes & GS_CHANGED_VSYNC)       app_configs->vsync          = gen_set_panel->vsync;
  if (gen_set_panel->changes & GS_CHANGED_HIGHDPI)     app_configs->highdpi        = gen_set_panel->highdpi;
  if (gen_set_panel->changes & GS_CHANGED_KOHRA_SPEED) app_configs->kohra_speed    = gen_set_panel->kohra_speed.value;
  if (gen_set_panel->changes & GS_CHANGED_KOHRA_SCALE) app_configs->kohra_scale    = gen_set_panel->kohra_scale.value;

  gen_set_panel->changes = 0;
}
