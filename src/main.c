/*
Cloned from quickstart `https://github.com/raylib-extras/raylib-quickstart` by Jeffery Myers, marked with CC0 1.0.
To view a copy of this license, visit https://creativecommons.org/publicdomain/zero/1.0/
*/

#include "raylib.h"
#include "rlgl.h"
#include "constants.h"
#include "resource_util.h"
#include "libraries/raygui.h"
#include "data/app_configs/app_configs.h"
#include "data/app_services/app_services.h"
#include "gameplay/camera/camera_service.h"
#include "render/chart_context.h"
#include "render/texture/texture_service.h"
#include "render/utils/drawing.h"
#include "windows/rgui_input_data.h"

#if defined(PLATFORM_DESKTOP)
    #define GLSL_VERSION 330
#else   // PLATFORM_ANDROID, PLATFORM_WEB
    #define GLSL_VERSION 100
#endif

// TODO: Is there a better way/place for this?
static void process_imported_project(const char* project_file, AppConfigs *app_configs, CachedFontProbes *font_probes,
                                     AppServices *app_services, ChartContext *chart_ctx)
{
  if (!TextIsEqual(GetFileName(project_file), "project.json")) return;

  audio_clock_pause(&chart_ctx->audio_clock);
  if (!chart_settings_load_from_project(&chart_ctx->chart_settings, app_configs->scroll_speed, project_file)) return;

  selection_service_unload(&app_services->selection_service);
  audio_clock_unload(&chart_ctx->audio_clock);
  audio_clock_load(&chart_ctx->audio_clock, app_configs->music_volume, chart_ctx->chart_settings.audio_path);

  if(chart_ctx->initialized) chart_context_clear(chart_ctx);
  chart_context_parse(chart_ctx);

  bool same_shader_path = TextIsEqual(chart_ctx->chart_settings.shader_fs_path, "");
  const char *fs_path = same_shader_path ? TextFormat(DEFAULT_CHART_SHADER_FS, GLSL_VERSION)
                                         : chart_ctx->chart_settings.shader_fs_path;
  chart_ctx->chart_shader.initialized = !same_shader_path;
  if (!(IsPathFile(fs_path) && IsFileExtension(fs_path, ".fs")))
  {
    fs_path = TextFormat(DEFAULT_CHART_SHADER_FS, GLSL_VERSION);
    chart_ctx->chart_shader.initialized = false;
  }

  UnloadShader(chart_ctx->chart_shader.shader);
  chart_ctx->chart_shader.shader         = LoadShader(TextFormat(DEFAULT_CHART_SHADER_VS, GLSL_VERSION), fs_path);
  chart_ctx->chart_shader.timing_loc     = GetShaderLocation(chart_ctx->chart_shader.shader, "timing");
  chart_ctx->chart_shader.screenSize_loc = GetShaderLocation(chart_ctx->chart_shader.shader, "screenSize");

  app_services_apply_chart(app_services, &chart_ctx->chart_settings, font_probes);
  release_free_memory();
}

int main()
{
  AppConfigs app_configs = app_configs_init();
  if(app_configs.vsync)   SetConfigFlags(FLAG_VSYNC_HINT);
  if(app_configs.highdpi) SetConfigFlags(FLAG_WINDOW_HIGHDPI);
  InitWindow(app_configs.screen_width, (int)aspect_ratio_get_height((float)app_configs.screen_width, app_configs.screen_ratio), "arkohra");
  SetExitKey(KEY_NULL);

  InitAudioDevice();
  CachedFontProbes font_probes = cached_font_probes_init();

  AppServices app_services = app_services_init(GLSL_VERSION, &font_probes);
  app_services_load_configs(&app_services, &app_configs);
  ChartContext chart_ctx = chart_context_init(GLSL_VERSION, app_configs.scroll_speed);

  TextureGroup texture_group = textures_init(); // For now contains kohra

  // TODO: Figure out where to put these elsewhere more sensible:
  // - project file dialog input ([ ] where appropriate to declare + [x] handling)
  RguiFileInput open_proj_input = rgui_fileinput_init("");
  list_push(&open_proj_input.extensions, ".json");

  // KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA
  float kohrotation = 0.0f;

  rlSetClipPlanes(0.01f, 100.0f);
  while (!WindowShouldClose())
  {
    if ((IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER)) && IsKeyPressed(KEY_O))
      open_proj_input.state.windowActive = true;

    if (IsFileDropped())
    {
      FilePathList dropped_file = LoadDroppedFiles();
      process_imported_project(dropped_file.paths[0], &app_configs, &font_probes,
                               &app_services, &chart_ctx);
      UnloadDroppedFiles(dropped_file);
    }

    // Logic/state handlers
    if(app_configs_handle_inputs(&app_configs))
    {
      app_services_load_configs(&app_services, &app_configs);
      release_free_memory();
    }
    app_services_apply_configs(&app_services, &app_configs, &chart_ctx);
    window_service_handle_inputs(&app_services.window_service);
    if (chart_ctx.initialized &&
        !window_inst_bounded_visible_cursor(&app_services.window_service.project_setting))
      selection_service_handle_inputs(&app_services.selection_service);
    track_service_update_scroll_offset(&app_services.track_service, &chart_ctx);
    window_service_window_check_oob(&app_services.window_service);
    chart_context_update_shader(&chart_ctx);
    chart_context_validate_layer(&chart_ctx);
    audio_clock_handle_inputs(&chart_ctx.audio_clock);
    camera_handle_main_window_resize(&chart_ctx.camera, app_configs.screen_ratio);

    BeginTextureMode(chart_ctx.gameplay_layer);
      rlMatrixMode(RL_PROJECTION);
      rlLoadIdentity();
      rlOrtho(0, GetScreenWidth(), GetScreenHeight(), 0, 0.0f, 1.0f);
      rlMatrixMode(RL_MODELVIEW);
      rlLoadIdentity();
      ClearBackground(WHITE);

      app_services_render_gameplay_scene(&app_services, &chart_ctx);
    EndTextureMode();

    BeginDrawing();
      ClearBackground(WHITE);

      chart_context_render_gameplay_layer(&chart_ctx);
      if(!chart_ctx.initialized) draw_starting_panel();
      app_services_render_windows(&app_services, &chart_ctx, &font_probes);
      if (app_configs.show_framerate) draw_framerate_thingy();

      GuiWindowFileDialog(&open_proj_input.state);

      // KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA
      if (app_configs.kohra) draw_kohra(&kohrotation, app_configs.kohra_speed, app_configs.kohra_scale, chart_ctx.camera, texture_group.kohra);

    // end the frame and get ready for the next one  (display frame, poll input, etc...)
    EndDrawing();

    if(rgui_fileinput_post_dialog(&open_proj_input))
      process_imported_project(open_proj_input.file, &app_configs, &font_probes,
                               &app_services, &chart_ctx);

    app_services_commit_configs(&app_services, &app_configs); // Post commiting to config
  }

  // Unload stuffs
  rgui_fileinput_unload(&open_proj_input);
  chart_context_unload(&chart_ctx);
  app_services_unload(&app_services);
  textures_unload(&texture_group);
  cached_font_probes_unload(&font_probes);
  CloseAudioDevice();

  app_configs_write_to_file(&app_configs); // One last config writing just in case

  // destroy the window and cleanup the OpenGL context
  CloseWindow();
  return 0;
}
