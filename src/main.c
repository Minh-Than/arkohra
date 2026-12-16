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
#include "data/app_configs/app_configs_services.h"
#include "data/chart_settings/chart_settings.h"
#include "data/fonts/fonts_service.h"
#include "data/selection/selection_service.h"
#include "gameplay/audio_service.h"
#include "gameplay/camera/camera_service.h"
#include "gameplay/chart_reader.h"
#include "render/hud/hud_services.h"
#include "render/notes/notes_service.h"
#include "render/render_service.h"
#include "render/texture/texture_service.h"
#include "render/track/track_service.h"
#include "render/utils/drawing.h"
#include "windows/command_palette/window.h"
#include "windows/project_setting/window.h"
#include "windows/rgui_input_data.h"
#include "windows/window_inst.h"
#include "windows/window_services.h"

#if defined(PLATFORM_DESKTOP)
    #define GLSL_VERSION 330
#else   // PLATFORM_ANDROID, PLATFORM_WEB
    #define GLSL_VERSION 100
#endif

// TODO: Is there a better way/place for this?
static void process_imported_project(const char* project_file, AppConfigs *app_configs, CachedFontProbes *font_probes,
                                     TrackService *track_service, NotesService *notes_service, HudService *hud_service, WindowService *window_service,
                                     ChartReader *chart_reader, RenderContext *render_ctx, SelectionService *selection_service,
                                     Shader *chart_shader, int *timing_loc, int *screenSize_loc)
{
  if (!TextIsEqual(GetFileName(project_file), "project.json")) return;

  ChartSettings *chart_settings = &render_ctx->chart_settings;
  AudioClock *audio_clock = &render_ctx->audio_clock;

  audio_clock_pause(audio_clock);
  if (!chart_settings_load_from_project(chart_settings, app_configs->scroll_speed, project_file)) return;

  selection_service_unload(selection_service);
  audio_clock_unload(audio_clock);
  audio_clock_load(audio_clock, app_configs->music_volume, chart_settings->audio_path);

  if(chart_reader->initialized) chart_reader_unload(chart_reader);
  *chart_reader = chart_reader_parse(chart_settings, audio_clock);

  const char *fs_path = TextIsEqual(chart_settings->shader_fs_path, "")
                        ? TextFormat(DEFAULT_CHART_SHADER_FS, GLSL_VERSION)
                        : chart_settings->shader_fs_path;
  if (!(IsPathFile(fs_path) && IsFileExtension(fs_path, ".fs")))
    fs_path = TextFormat(DEFAULT_CHART_SHADER_FS, GLSL_VERSION);

  UnloadShader(*chart_shader);
  *chart_shader   = LoadShader(TextFormat(DEFAULT_CHART_SHADER_VS, GLSL_VERSION), fs_path);
  *timing_loc     = GetShaderLocation(*chart_shader, "timing");
  *screenSize_loc = GetShaderLocation(*chart_shader, "screenSize");

  track_service_apply_chart(track_service, chart_settings);
  notes_service_apply_chart(notes_service, chart_settings);
  hud_service_apply_chart  (hud_service  , chart_settings, font_probes);

  ProjSettingData *project_setting = (ProjSettingData *)window_service->project_setting.data;
  proj_setting_apply_chart(project_setting, chart_settings, font_probes);

  release_free_memory();
}

int main()
{
  AppConfigs app_configs = app_configs_init();

  if(app_configs.vsync)   SetConfigFlags(FLAG_VSYNC_HINT);
  if(app_configs.highdpi) SetConfigFlags(FLAG_WINDOW_HIGHDPI);
  InitWindow(app_configs.screen_width,
             (int)aspect_ratio_get_height((float)app_configs.screen_width, app_configs.screen_ratio),
             "arkohra");
  SetExitKey(KEY_NULL);

  InitAudioDevice();

  CachedFontProbes font_probes       = cached_font_probes_init();
  TrackService track_service         = track_service_init (GLSL_VERSION);
  NotesService notes_service         = notes_service_init (GLSL_VERSION);
  HudService hud_service             = hud_service_init   (GLSL_VERSION, &font_probes);
  WindowService window_service       = window_service_init(GLSL_VERSION, &font_probes);
  SelectionService selection_service = selection_service_init();
  TextureGroup texture_group = textures_init(); // For now contains kohra

  notes_service_load_configs (&notes_service , &app_configs);
  hud_service_load_configs   (&hud_service   , &app_configs);
  window_service_load_configs(&window_service, &app_configs);

  // TODO: ChartReader + RenderContext as a whole feels too random
  ChartReader chart_reader = { 0 };
  RenderContext render_ctx = render_context_init(app_configs.scroll_speed);

  // TODO: Figure out where to put these elsewhere more sensible:
  // - [ ] chart shader + uniform locations
  // - [ ] gameplay render texture
  // - [x] music thing
  // - [ ] project file dialog input (drawing + handling)
  Shader chart_shader = LoadShader(TextFormat(DEFAULT_CHART_SHADER_VS, GLSL_VERSION),
                                   TextFormat(DEFAULT_CHART_SHADER_FS, GLSL_VERSION));
  int timing_loc     = GetShaderLocation(chart_shader, "timing");
  int screenSize_loc = GetShaderLocation(chart_shader, "screenSize");

  RenderTexture2D target = LoadRenderTexture(GetRenderWidth(), GetRenderHeight());
  SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

  RguiFileInput open_proj_input = rgui_fileinput_init("");
  list_push(&open_proj_input.extensions, ".json");

  // KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA
  float kohrotation = 0.0f;
  // KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA

  rlSetClipPlanes(0.01f, 100.0f);
  while (!WindowShouldClose())
  {
    if ((IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER)) &&
        IsKeyPressed(KEY_O))
    {
      open_proj_input.state.windowActive = true;
    }
    if (IsFileDropped())
    {
      FilePathList dropped_file = LoadDroppedFiles();
      const char *project_file = dropped_file.paths[0];
      process_imported_project(project_file, &app_configs, &font_probes,
                               &track_service, &notes_service, &hud_service, &window_service,
                               &chart_reader, &render_ctx, &selection_service,
                               &chart_shader, &timing_loc, &screenSize_loc);
      UnloadDroppedFiles(dropped_file);
    }

    // Logic/state handlers
    app_configs_handle_inputs(&app_configs, &window_service);
    app_configs_apply_values(&app_configs, &notes_service, &hud_service, &chart_reader,
                             &render_ctx.chart_settings, &render_ctx.audio_clock, &render_ctx.camera);
    track_service_update_scroll_offset(&track_service, &render_ctx, &chart_reader);
    audio_clock_handle_inputs(&render_ctx.audio_clock);
    window_service_handle_inputs(&window_service);
    window_service_window_check_oob(&window_service);
    camera_handle_main_window_resize(&render_ctx.camera, app_configs.screen_ratio);
    if(!chart_reader.initialized)
    {
      if (!window_inst_bounded_visible_cursor(&window_service.project_setting))
        selection_service_handle_inputs(&selection_service);
    }

    if (target.texture.width != GetRenderWidth() || target.texture.height != GetRenderHeight())
    {
      UnloadRenderTexture(target);
      target = LoadRenderTexture(GetRenderWidth(), GetRenderHeight());
      SetTextureWrap(target.texture, TEXTURE_WRAP_CLAMP);
      SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
    }

    BeginTextureMode(target);
      rlMatrixMode(RL_PROJECTION);
      rlLoadIdentity();
      rlOrtho(0, GetScreenWidth(), GetScreenHeight(), 0, 0.0f, 1.0f);
      rlMatrixMode(RL_MODELVIEW);
      rlLoadIdentity();
      ClearBackground(WHITE);

      // Gameplay scene in order: Base track -> Notes -> Sky Input/Label -> HUD -> Windows
      track_service_render_base_track(&track_service, &render_ctx, &chart_reader.render_lists);
      notes_service_render(&notes_service, &render_ctx, &chart_reader, &selection_service.raycast_results);
      track_service_render_sky_input(&track_service, &render_ctx, &chart_reader.render_lists);
      hud_service_render(&hud_service, &render_ctx);
    EndTextureMode();

    BeginDrawing();
      ClearBackground(WHITE);

      // Rendering gameplay scene layer...
      float timing = (audio_clock_get_time_ms(&render_ctx.audio_clock) - render_ctx.chart_settings.audio_offset);
      float screen_size[2] = {(float)GetRenderWidth(), (float)GetRenderHeight()};
      SetShaderValue(chart_shader, timing_loc, &timing, SHADER_UNIFORM_FLOAT);
      SetShaderValue(chart_shader, screenSize_loc, &screen_size, SHADER_UNIFORM_VEC2);

      BeginShaderMode(chart_shader);
        DrawTexturePro(target.texture,
                       (Rectangle){ 0, 0, (float)target.texture.width, (float)-target.texture.height },
                       (Rectangle){ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() },
                       Vector2Zero(), 0.0f, WHITE);
      EndShaderMode();

      if(!chart_reader.initialized) draw_starting_panel();

      // Windows
      cmd_palette_draw (&window_service.command_palette, (CmdPltData *)window_service.command_palette.data);
      proj_setting_draw(&window_service.project_setting, (ProjSettingData *)window_service.project_setting.data,
                        &chart_reader.timing_groups, &font_probes, chart_reader.initialized);
      window_service_commit_configs(&window_service, &app_configs);

      if (app_configs.show_framerate) draw_framerate_thingy();

      GuiWindowFileDialog(&open_proj_input.state);

      // KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA
      if (app_configs.kohra) draw_kohra(&kohrotation, app_configs.kohra_speed, app_configs.kohra_scale, render_ctx.camera, texture_group.kohra);
      // KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA KOHRA

    // end the frame and get ready for the next one  (display frame, poll input, etc...)
    EndDrawing();

    if(open_proj_input.state.SelectFilePressed)
    {
      bool is_valid = false;
      if (open_proj_input.extensions.size == 0) is_valid = true;
      else
      {
        for (int i = 0; i < open_proj_input.extensions.size; i++)
        {
          const char* ext = (char *)list_get(&open_proj_input.extensions, i);
          is_valid = IsFileExtension(open_proj_input.state.fileNameText, ext);
          if (is_valid) break;
        }
      }
      if(is_valid)
        text_copy_bounded(open_proj_input.file, sizeof(open_proj_input.file),
                          TextFormat("%s%s%s", open_proj_input.state.dirPathText, PATH_SEPERATOR, open_proj_input.state.fileNameText));

      const char* project_file = open_proj_input.file;
      process_imported_project(project_file, &app_configs, &font_probes,
                               &track_service, &notes_service, &hud_service, &window_service,
                               &chart_reader, &render_ctx, &selection_service,
                               &chart_shader, &timing_loc, &screenSize_loc);
      open_proj_input.state.SelectFilePressed = false;
    }
  }

  rgui_fileinput_unload(&open_proj_input);

  audio_clock_unload(&render_ctx.audio_clock);
  CloseAudioDevice();

  // Unload stuffs
  chart_reader_unload(&chart_reader);
  track_service_unload(&track_service);
  notes_service_unload(&notes_service);
  hud_service_unload(&hud_service);
  textures_unload(&texture_group);
  windows_service_unload(&window_service);
  cached_font_probes_unload(&font_probes);
  selection_service_unload(&selection_service);
  UnloadShader(chart_shader);

  // One last config writing just in case
  app_configs_write_to_file(&app_configs);

  // destroy the window and cleanup the OpenGL context
  CloseWindow();
  return 0;
}
