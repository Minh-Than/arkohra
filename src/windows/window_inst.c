#include <math.h>
#include <stdlib.h>
#include "libraries/raygui.h"
#include "raylib.h"
#include "windows/command_palette/window.h"
#include "window_inst.h"

WindowInst window_inst_init(WindowType type, int x, int y, int width, int height)
{
  return (WindowInst){
    .data       = NULL,
    .x          = x,
    .y          = y,
    .width      = width,
    .height     = height,
    .type       = type,
    .is_visible = false
  };
}

Rectangle window_inst_get_rect(WindowInst *window_inst)
{
  return (Rectangle){
    (float)window_inst->x,
    (float)window_inst->y,
    (float)window_inst->width,
    (float)window_inst->height
  };
}

bool window_inst_bounded_cursor(WindowInst *window_inst)
{
  return CheckCollisionPointRec(GetMousePosition(), window_inst_get_rect(window_inst));
}

bool window_inst_bounded_visible_cursor(WindowInst *window_inst)
{
  return window_inst->is_visible && window_inst_bounded_cursor(window_inst);
}

void window_inst_ui_update(WindowInst *window_inst, int x, int y, int width, int height)
{
  window_inst->x        = x;
  window_inst->y        = y;
  window_inst->width    = width;
  window_inst->height   = height;
}

void window_inst_open(WindowInst *window_inst)
{
  window_inst->is_visible = true;
  switch (window_inst->type) {
    case WINDOW_COMMAND_PALETTE: {
      CmdPltData *data          = (CmdPltData *)window_inst->data;
      data->search_edit_node    = true;
      break;
    }
    case WINDOW_PROJECT_SETTING: break;
  }
}

void window_inst_close(WindowInst *window_inst)
{
  window_inst->is_visible = false;
  switch (window_inst->type) {
    case WINDOW_COMMAND_PALETTE: {
      CmdPltData *data          = (CmdPltData *)window_inst->data;
      data->search_edit_node    = false;
      break;
    }
    case WINDOW_PROJECT_SETTING: break;
  }
}

void window_inst_toggle(WindowInst *window_inst)
{
  if (window_inst->is_visible) window_inst_close(window_inst);
  else window_inst_open(window_inst);
}

void window_inst_drag_resize(WindowInst *window_inst, int min_width, int min_height)
{
  Rectangle rect = (Rectangle){ 
    (float)window_inst->x,
    (float)window_inst->y,
    (float)window_inst->width,
    (float)window_inst->height
  };
  Rectangle handle  = (Rectangle){ rect.x + rect.width  - 10,
                                   rect.y + rect.height - 10,
                                   20, 20 };
  if (window_inst->resizing)
  {
    window_inst->width  = fmaxf(min_width, fminf(GetScreenWidth() , GetMouseX() - window_inst->x));
    window_inst->height = fmaxf(min_height, fminf(GetScreenHeight(), GetMouseY() - window_inst->y));
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) window_inst->resizing = false;
  }
  else if (CheckCollisionPointRec(GetMousePosition(), handle) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    window_inst->resizing = true;

  Rectangle top_bar = (Rectangle){ rect.x, rect.y, rect.width, 24.0f };
  if(window_inst->dragging)
  {
    window_inst->x = fmaxf(top_bar.height - top_bar.width + 16.0f,
                           fminf(GetScreenWidth() - top_bar.height - 16.0f,
                                 GetMouseX() - window_inst->dragging_pos.x));
    window_inst->y = fmaxf(0.0f,
                           fminf(GetScreenHeight() - top_bar.height,
                                 GetMouseY() - window_inst->dragging_pos.y));
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) window_inst->dragging = false;
  }
  else if (CheckCollisionPointRec(GetMousePosition(), top_bar) &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
  {
    window_inst->dragging = true;
    window_inst->dragging_pos.x = GetMouseX() - window_inst->x;
    window_inst->dragging_pos.y = GetMouseY() - window_inst->y;
  }

  DrawTriangle((Vector2){ handle.x + 8, handle.y + 8 },
               (Vector2){ handle.x + 8, handle.y - 2 },
               (Vector2){ handle.x - 2, handle.y + 8 }, GRAY);
}

void window_inst_oob_reposition(WindowInst *window_inst)
{
  Rectangle window_app_rect  = { .x = 0.0f, .y = 0.0f,
                                 .width = (float)GetScreenWidth(), .height = (float)GetScreenHeight() };
  Rectangle window_inst_rect = { .x = (float)window_inst->x, .y = (float)window_inst->y,
                                 .width = (float)window_inst->width, .height = (float)window_inst->height };
  if (!CheckCollisionRecs(window_app_rect, window_inst_rect))
  {
    window_inst->x = 0.0f;
    window_inst->y = 0.0f;
  }
}

void window_inst_unload(WindowInst *window_inst)
{
  free(window_inst->data);
  window_inst->data = NULL;
}
