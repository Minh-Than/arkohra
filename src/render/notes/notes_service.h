#ifndef NOTES_SERVICE_H
#define NOTES_SERVICE_H

#include "data/app_configs/app_configs.h"
#include "data/custom_types/dynamic_list.h"
#include "data/gameplay_events/arc_shader.h"
#include "render/mesh_renderable.h"
#include "render/chart_context.h"
#include "render/texture/skin_side.h"

typedef struct {
  Texture2D tap_tex, hold_tex, height_indicator_tex, arc_tex, arccap_tex, arctap_tex, arctap_shadow_tex;
  MeshRenderable tap, hold, arc_segment, arc_shadow, arccap, arc_head, height_indicator, arctap, arctap_shadow;
  ArcShader       arc_shader;

  SkinSide skin_side;
  bool colorblind;
}NotesService;

NotesService notes_service_init(int glsl);
void notes_service_render(NotesService *notes_service, ChartContext *chart_ctx, List *raycast_results);
void notes_service_load_configs(NotesService *notes_service, const AppConfigs *app_configs);
void notes_service_apply_chart(NotesService *notes_service, ChartSettings *chart_settings);
void notes_service_unload(NotesService *notes_service);

#endif // NOTES_SERVICE_H
