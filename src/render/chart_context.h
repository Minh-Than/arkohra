# ifndef RENDER_SERVICE_H
# define RENDER_SERVICE_H

#include "raylib.h"
#include "data/custom_types/dynamic_list.h"
#include "data/chart_settings/chart_settings.h"
#include "gameplay/audio_service.h"
#include "render/note_render_lists.h"

typedef struct
{
  Shader shader;
  int timing_loc;
  int screenSize_loc;
  bool initialized;
} ChartShader;

typedef struct
{
  NoteRenderLists render_lists;
  Camera3D        camera;
  ChartSettings   chart_settings;
  AudioClock      audio_clock;
  List            timing_groups;

  double low_z_clip, high_z_clip;
  bool   initialized;
  int    tap_counter, hold_counter, arc_counter, arctap_counter;

  ChartShader chart_shader;
  RenderTexture2D gameplay_layer;
} ChartContext;

ChartContext chart_context_init(int glsl, float scroll_speed);
void chart_context_parse(ChartContext *chart_ctx);
void chart_context_update_shader(ChartContext *chart_ctx);
void chart_context_validate_layer(ChartContext *chart_ctx);
void chart_context_render_gameplay_layer(ChartContext *chart_ctx);
void chart_context_clear(ChartContext *chart_ctx);
void chart_context_unload(ChartContext *chart_ctx);

#endif // RENDER_SERVICE_H
