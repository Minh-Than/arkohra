#ifndef WINDOW_INST_H
#define WINDOW_INST_H

#include "raylib.h"
#include <stdbool.h>

typedef enum
{
  WINDOW_COMMAND_PALETTE,
  WINDOW_PROJECT_SETTING
} WindowType;

typedef struct
{
  void *     data;
  float      x, y, width, height;
  WindowType type;
  bool       is_visible;

  bool    resizing, dragging;
  Vector2 dragging_pos;
} WindowInst;

WindowInst window_inst_init(WindowType type, int x, int y, int width, int height);
Rectangle window_inst_get_rect(WindowInst *window_inst);
bool window_inst_bounded_cursor(WindowInst *window_inst);
bool window_inst_bounded_visible_cursor(WindowInst *window_inst);
void window_inst_ui_update(WindowInst *window_inst, int x, int y, int width, int height);
void window_inst_open(WindowInst *window_inst);
void window_inst_close(WindowInst *window_inst);
void window_inst_toggle(WindowInst *window_inst);
void window_inst_drag_resize(WindowInst *window_inst, int min_width, int min_height);
void window_inst_oob_reposition(WindowInst *window_inst);
void window_inst_unload(WindowInst *window_inst);

#endif // WINDOW_INST_H
