#include <string.h>
#include <stdio.h>
#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "constants.h"
#include "chart_context.h"
#include "chart_context_services.h"
#include "color_services.h"
#include "data/chart_timing_groups/chart_timing_group.h"
#include "data/custom_types/dynamic_list.h"
#include "data/gameplay_events/gameplay_events.h"
#include "data/gameplay_events/scenecontrol/scenecontrols.h"
#include "gameplay/arc_formula.h"
#include "gameplay/camera/camera_service.h"
#include "render/note_render_lists.h"

ChartContext chart_context_init(int glsl, float scroll_speed)
{
  ChartContext chart_ctx = {
    .render_lists   = (NoteRenderLists){ 0 },
    .camera         = camera_init_playfield(),
    .chart_settings = chart_settings_init(scroll_speed),
    .audio_clock    = { 0 },
    .initialized    = false,
    .tap_counter    = 0,
    .hold_counter   = 0,
    .arc_counter    = 0,
    .arctap_counter = 0,
  };

  Shader chart_shader = LoadShader(TextFormat(DEFAULT_CHART_SHADER_VS, glsl),
                                   TextFormat(DEFAULT_CHART_SHADER_FS, glsl));
  int timing_loc     = GetShaderLocation(chart_shader, "timing");
  int screenSize_loc = GetShaderLocation(chart_shader, "screenSize");
  chart_ctx.chart_shader = (ChartShader){ .shader = chart_shader, .timing_loc = timing_loc, .screenSize_loc = screenSize_loc };

  list_init(&chart_ctx.timing_groups, sizeof(ChartTimingGroup));
  render_lists_init(&chart_ctx.render_lists);
  chart_ctx.gameplay_layer = LoadRenderTexture(GetRenderWidth(), GetRenderHeight());
  SetTextureFilter(chart_ctx.gameplay_layer.texture, TEXTURE_FILTER_BILINEAR);

  return chart_ctx;
}

static bool parse_aff_header(char *line, ChartSettings *chart_settings)
{
  bool end_of_header = strcmp(line, "-") == 0;

  if (strstr(line, "AudioOffset") != NULL)
  {
    if(strncmp(line, "AudioOffset:", 12) == 0)
    {
      int offset;
      int matched = sscanf(line, "AudioOffset:%d", &offset);
      if (matched != 1) return end_of_header;
      chart_settings->audio_offset = offset;
    }
  }

  return end_of_header;
}

static void parse_aff_lines(char *line, ChartContext *chart_ctx, int *tg_count, int *current_tg)
{
  ChartTimingGroup *tg = (ChartTimingGroup *)list_get(&chart_ctx->timing_groups, *current_tg);
  RawEventType type = determine_type(line);
  switch (type)
  {
    case TIMING_GROUP: timing_group_parse_aff(&chart_ctx->timing_groups, line, tg_count, current_tg);     break;
    case TIMING_EVENT: timing_event_parse_aff(&tg->timing_events, line, current_tg);                      break;
    case TAP:          tap_parse_aff(&tg->taps, line, current_tg);                                        break;
    case HOLD:         hold_parse_aff(&tg->holds, line, current_tg);                                      break;
    case ARC:          arc_parse_aff(&tg->arcs, &tg->arctaps, line, current_tg, &chart_ctx->arc_counter); break;
    case SCENECONTROL: scenecontrol_parse_aff(tg, line);                                                  break;
    default: break;
  }
}

static void post_process_channel(ValueChannel *channel)
{
  int prev_value = 0;
  list_sort_by(&channel->keyframes, value_kf_compare_start_timing_asc);
  for (int j = 0; j < channel->keyframes.size; j++)
  {
    ValueKeyframe *kf = (ValueKeyframe *)list_get(&channel->keyframes, j);
    if (j == 0) { prev_value = kf->next_value; continue; }
    kf->prev_value = prev_value;
    prev_value = kf->next_value;
  }
}

static void post_process_arg_segments(ChartSettings *chart_settings, ChartTimingGroup *tg, struct Arc *arc)
{
  List *timing_events  = &tg->timing_events;

  int arc_duration     = arc->end_timing - arc->start_timing;
  float segment_length = calculate_arc_segment_length(arc_duration, arc->arc_res * tg->props.arc_res);
  int segment_count    = (int)ceilf(arc_duration / segment_length);
  segment_count        = (int)fmax(segment_count, 1);

  int segment_timing = arc->start_timing;
  int curr_timing    = 0;
  struct Arc temp_arc = {
    .x1 = arc->x1, .y1 = arc->y1,
    .x2 = arc->x2, .y2 = arc->y2,
    .start_timing  = 0,
    .end_timing    = arc->end_timing - arc->start_timing,
    .type          = arc->type
  };

  for (int i = 0; i < segment_count; i++)
  {
    bool is_0_ms    = arc->end_timing == arc->start_timing;
    int increment   = roundf(fminf(arc->end_timing - arc->start_timing - curr_timing, segment_length));
    double start_fp = get_floor_position(timing_events, curr_timing + arc->start_timing);
    double end_fp   = get_floor_position(timing_events, curr_timing + arc->start_timing + increment);

    ArcSegmentRender segment_render = {
      .arc_id           = arc->id,
      .timing_group     = arc->timing_group,
      .start_fp         = start_fp,
      .end_fp           = end_fp,
      .start_timing     = segment_timing,
      .end_timing       = segment_timing + increment,
      .arc_start_timing = arc->start_timing,
      .arc_end_timing   = arc->end_timing,
      .arc_color        = arc->color,
      .world_x1         = is_0_ms ? arc_x_to_world(arc->x1) : arc_world_x_at(curr_timing            , &temp_arc),
      .world_y1         = is_0_ms ? arc_y_to_world(arc->y1) : arc_world_y_at(curr_timing            , &temp_arc),
      .world_x2         = is_0_ms ? arc_x_to_world(arc->x2) : arc_world_x_at(curr_timing + increment, &temp_arc),
      .world_y2         = is_0_ms ? arc_y_to_world(arc->y2) : arc_world_y_at(curr_timing + increment, &temp_arc),
    };
    list_push(&tg->arc_segments, &segment_render);

    segment_timing += increment;
    curr_timing    += increment;
  }
}

static void parse_post_process(ChartContext *chart_ctx)
{
  for(int i = 0; i < chart_ctx->timing_groups.size; i++)
  {
    ChartTimingGroup *tg = (ChartTimingGroup *)list_get(&chart_ctx->timing_groups, i);
    list_sort_by(&tg->timing_events, timing_event_compare_timing_asc);
    recalculate_floor_position(tg);
    list_shrink(&tg->timing_events);

    post_process_channel(&tg->hidegroup_channel);
    post_process_channel(&tg->groupalpha_channel);
    post_process_channel(&tg->enwidencamera_channel);
    post_process_channel(&tg->enwidenlanes_channel);
    list_shrink(&tg->hidegroup_channel.keyframes);
    list_shrink(&tg->groupalpha_channel.keyframes);
    list_shrink(&tg->enwidencamera_channel.keyframes);
    list_shrink(&tg->enwidenlanes_channel.keyframes);

    // Beatlines
    if (tg->value == 0)
    {
      tg->beatlines = beatline_generate(tg, chart_ctx->audio_clock.total_audio_length, chart_ctx->chart_settings.audio_offset,
                                        color_from_rgba(BEATLINE_CL), BEATLINE_THICKNESS);
      list_sort_by(&tg->beatlines, beatline_compare_fp_asc);
      list_shrink(&tg->beatlines);
    }

    // Arcs
    list_sort_by(&tg->arcs, arc_compare_start_timing_asc);
    list_shrink(&tg->arcs);
    for (int j = 0; j < tg->arcs.size; j++)
    {
      struct Arc *arc = (struct Arc *)list_get(&tg->arcs, j);
      arc->start_fp = get_floor_position(&tg->timing_events, arc->start_timing);
      arc->end_fp   = get_floor_position(&tg->timing_events, arc->end_timing);

      struct Arc low_target  = { .start_timing = arc->end_timing - 1 };
      struct Arc high_target = { .start_timing = arc->end_timing + 1 };
      int start_idx = bisect_left(&tg->arcs, &low_target, arc_compare_start_timing_asc);
      int end_idx = bisect_right(&tg->arcs, &high_target, arc_compare_start_timing_asc);
      for (int k = start_idx; k < end_idx; k++)
      {
        struct Arc *connected_arc = (struct Arc *)list_get(&tg->arcs, k);
        if (connected_arc == arc) continue;
        if (fabsf(connected_arc->x1 - arc->x2) > 1e-6 ||
            fabsf(connected_arc->y1 - arc->y2) > 1e-6) continue;

        if (!(connected_arc->is_void ^ arc->is_void))
        {
          connected_arc->is_head = false;
          arc->next_arc = connected_arc;
          connected_arc->prev_arc = arc;
        }
      }
      post_process_arg_segments(&chart_ctx->chart_settings, tg, arc);
    };
    list_sort_by(&tg->arc_segments, arc_segment_render_compare_start_fp_asc);
    list_shrink(&tg->arc_segments);
    arc_segment_render_build_tree(&tg->arc_segments_tree, &tg->arc_segments, 0, tg->arc_segments.size - 1);

    // Arctaps
    for (int j = 0; j < tg->arctaps.size; j++)
    {
      ArcTap *arctap = (ArcTap *)list_get(&tg->arctaps, j);
      arctap->id     = chart_ctx->arctap_counter++;
      arctap->fp     = get_floor_position(&tg->timing_events, arctap->timing);
    }
    list_sort_by(&tg->arctaps, arctap_compare_fp_asc);
    list_shrink(&tg->arctaps);

    // Holds
    for (int j = 0; j < tg->holds.size; j++)
    {
      Hold *hold     = (Hold *)list_get(&tg->holds, j);
      hold->id       = chart_ctx->hold_counter++;
      hold->start_fp = get_floor_position(&tg->timing_events, hold->start_timing);
      hold->end_fp   = get_floor_position(&tg->timing_events, hold->end_timing);
    }
    list_sort_by(&tg->holds, hold_compare_start_fp_asc);
    list_shrink(&tg->holds);
    hold_build_tree(&tg->holds_tree, &tg->holds, 0, tg->holds.size - 1);

    // Taps
    for (int j = 0; j < tg->taps.size; j++)
    {
      Tap *tap = (Tap *)list_get(&tg->taps, j);
      tap->id  = chart_ctx->tap_counter++;
      tap->fp  = get_floor_position(&tg->timing_events, tap->timing);

      for (int k = 0; k < tg->arctaps.size; k++)
      {
        ArcTap *arctap = (ArcTap *)list_get(&tg->arctaps, k);
        if (abs(arctap->timing - tap->timing) < 2)
        {
          struct Arc compare_arc = { .id = arctap->arc_id };
          struct Arc *arc = (struct Arc *)list_find(&tg->arcs, &compare_arc, arc_compare_id_eq);
          if (arc != NULL)
          {
            float x = arc_world_x_at(arctap->timing, arc);
            float y = arc_world_y_at(arctap->timing, arc);
            list_push(&tap->connector_x, &x);
            list_push(&tap->connector_y, &y);
          }
        }
      }
    }
    list_sort_by(&tg->taps, tap_compare_fp_asc);
    list_shrink(&tg->taps);
  }
  list_shrink(&chart_ctx->timing_groups);
}

void chart_context_parse(ChartContext *chart_ctx)
{
  char *aff_data = LoadFileText(chart_ctx->chart_settings.chart_path);
  if (aff_data == NULL) return;

  List tgs; list_init(&tgs, sizeof(ChartTimingGroup));
  ChartTimingGroup init_tg = timing_group_init();
  list_push(&tgs, &init_tg);
  chart_ctx->timing_groups = tgs;

  chart_ctx->render_lists = (NoteRenderLists){ 0 };
  render_lists_init(&chart_ctx->render_lists);

  chart_ctx->low_z_clip  = z_to_floor_position(   9.0, chart_ctx->chart_settings.base_bpm, chart_ctx->chart_settings.scroll_speed);
  chart_ctx->high_z_clip = z_to_floor_position(-100.0, chart_ctx->chart_settings.base_bpm, chart_ctx->chart_settings.scroll_speed);

  bool is_header = true;
  int tg_count   = 1;
  int current_tg = 0;

  char *cursor = aff_data;
  while (*cursor != '\0')
  {
    char *line    = cursor;
    char *newline = strchr(cursor, '\n');

    if (newline != NULL) { *newline = '\0'; cursor = newline + 1; }
    else                 { cursor += strlen(cursor); }

    // Handle CRLF
    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\r') line[len - 1] = '\0';

    line = trim_whitespace(line);

    if (is_header)
    {
      if (parse_aff_header(line, &chart_ctx->chart_settings)) is_header = false;
      continue;
    }

    if(strcmp(line, "};") == 0) { current_tg = 0; continue; }

    parse_aff_lines(line, chart_ctx, &tg_count, &current_tg);
  }

  UnloadFileText(aff_data);

  parse_post_process(chart_ctx);
  chart_ctx->initialized = true;
  // chart_reader_print(&chart_reader);
}

void chart_context_update_shader(ChartContext *chart_ctx)
{
  if (!chart_ctx->chart_shader.initialized) return;
  float timing = (audio_clock_get_time_ms(&chart_ctx->audio_clock) - chart_ctx->chart_settings.audio_offset);
  float screen_size[2] = {(float)GetRenderWidth(), (float)GetRenderHeight()};
  SetShaderValue(chart_ctx->chart_shader.shader, chart_ctx->chart_shader.timing_loc, &timing, SHADER_UNIFORM_FLOAT);
  SetShaderValue(chart_ctx->chart_shader.shader, chart_ctx->chart_shader.screenSize_loc, &screen_size, SHADER_UNIFORM_VEC2);
}

void chart_context_validate_layer(ChartContext *chart_ctx)
{
  if (chart_ctx->gameplay_layer.texture.width != GetRenderWidth() || chart_ctx->gameplay_layer.texture.height != GetRenderHeight())
  {
    UnloadRenderTexture(chart_ctx->gameplay_layer);
    chart_ctx->gameplay_layer = LoadRenderTexture(GetRenderWidth(), GetRenderHeight());
    SetTextureWrap(chart_ctx->gameplay_layer.texture, TEXTURE_WRAP_CLAMP);
    SetTextureFilter(chart_ctx->gameplay_layer.texture, TEXTURE_FILTER_BILINEAR);
  }
}

void chart_context_begin_gameplay_layer(ChartContext *chart_ctx, AppServices *app_services)
{
  BeginTextureMode(chart_ctx->gameplay_layer);
    rlMatrixMode(RL_PROJECTION);
    rlLoadIdentity();
    rlOrtho(0, GetScreenWidth(), GetScreenHeight(), 0, 0.0f, 1.0f);
    rlMatrixMode(RL_MODELVIEW);
    rlLoadIdentity();
    ClearBackground(WHITE);

    app_services_render_gameplay_scene(app_services, chart_ctx);
  EndTextureMode();
}

void chart_context_render_gameplay_layer(ChartContext *chart_ctx)
{
  BeginShaderMode(chart_ctx->chart_shader.shader);
    DrawTexturePro(chart_ctx->gameplay_layer.texture,
                   (Rectangle){ 0, 0, (float)chart_ctx->gameplay_layer.texture.width, (float)-chart_ctx->gameplay_layer.texture.height },
                   (Rectangle){ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() },
                   Vector2Zero(), 0.0f, WHITE);
  EndShaderMode();
}

void chart_context_clear(ChartContext *chart_ctx)
{
  chart_ctx->initialized = false;
  chart_ctx->tap_counter = 0;
  chart_ctx->hold_counter = 0;
  chart_ctx->arc_counter = 0;
  chart_ctx->arctap_counter = 0;
  render_lists_unload(&chart_ctx->render_lists);
  for (int i = 0; i < chart_ctx->timing_groups.size; i++)
    timing_group_unload((ChartTimingGroup *)list_get(&chart_ctx->timing_groups, i));
  list_free(&chart_ctx->timing_groups);
}

void chart_context_unload(ChartContext *chart_ctx)
{
  audio_clock_unload(&chart_ctx->audio_clock);
  UnloadShader(chart_ctx->chart_shader.shader);
  chart_context_clear(chart_ctx);
}
