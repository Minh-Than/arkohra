#ifndef DRAWING_UTILS_H
#define DRAWING_UTILS_H

#include "raylib.h"
#include "rlgl.h"
#include "raymath.h" // IWYU pragma: export

void draw_starting_panel();
void draw_framerate_thingy();
void draw_kohra(float *kohrotation, float kohra_speed, float kohra_scale, Camera3D camera, Texture2D kohra);
void DrawKohraCube(Texture2D texture, Vector3 position,
                   float width, float height, float length,
                   Vector3 rotations, Vector3 axes,
                   Vector3 translation, Vector3 scale,
                   Color color);
void DrawConnector(Vector3 start, Vector3 end, float thick, Color color);
void DrawBeatline(float z_pos, float thick, Color color);

#endif // DRAWING_UTILS_H
