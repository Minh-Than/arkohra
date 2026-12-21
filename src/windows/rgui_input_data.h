#ifndef RGUI_INPUT_DATA_H
#define RGUI_INPUT_DATA_H

#include <sys/param.h>
#include "data/custom_types/dynamic_list.h"
#include "libraries/gui_window_file_dialog.h"

#define RGUI_INPUT_TEXT_CAP 256

// For rgui_textinput_font() usage
typedef struct {
  char text[RGUI_INPUT_TEXT_CAP];
  char snapshot[RGUI_INPUT_TEXT_CAP];
  bool edit;
} RguiTextInput;

int rgui_textinput_draw_font(Rectangle bounds, char *text, int textSize, float fontSize, float spacing, bool editMode, List *fontList);
RguiTextInput rgui_textinput_init(const char* value);

// For GuiTextBox() usage
typedef struct {
  char text[RGUI_INPUT_TEXT_CAP];
  bool edit;
} RguiTextSimpleInput;

typedef struct {
  char text[RGUI_INPUT_TEXT_CAP];
  bool edit;
  int value;
} RguiIntInput;

RguiIntInput rgui_intinput_init(int value);
int rgui_intinput_textbox(RguiIntInput *input, Rectangle rect, int min, int max);

typedef struct {
  char text[RGUI_INPUT_TEXT_CAP];
  bool edit;
  float value;
} RguiFloatInput;

RguiFloatInput rgui_floatinput_init(float value, int decimals);
int rgui_floatinput_textbox(RguiFloatInput *input, Rectangle rect, int decimal, float min, float max);
int rgui_floatinput_spinner(RguiFloatInput *input, Rectangle rect, int decimal, float min, float max, float increment);

typedef struct {
  List extensions;
  char file[MAXPATHLEN];
  GuiWindowFileDialogState state;
} RguiFileInput;

RguiFileInput rgui_fileinput_init(const char* path);
int rgui_fileinput_button(RguiFileInput *input, Rectangle rect);
bool rgui_fileinput_dialog(RguiFileInput *input);
bool rgui_fileinput_post_dialog(RguiFileInput *input);
void rgui_fileinput_unload(RguiFileInput *input);

typedef struct {
  char list[MAXPATHLEN];
  bool edit;
  int option;
} RguiSelectInput;

RguiSelectInput rgui_selectinput_init(const char* list, int option);
int rgui_selectinput_dropdown(RguiSelectInput *input, Rectangle rect);
int rgui_selectinput_toggles(RguiSelectInput *input, Rectangle rect);

// For GuiSliderBar and similar stuffs
typedef struct {
  float value;
} RguiRawFloatInput;

RguiRawFloatInput rgui_rawfloatinput_init(float value);

#endif // RGUI_INPUT_DATA_H
