#include "constants.h"
#include "drawing.h"
#include "resource_util.h"
#include "libraries/memu.h"
#include "libraries/raygui.h"

void draw_starting_panel()
{
  int width = GetScreenWidth();
  int height = GetScreenHeight();
  DrawRectangle(0, 0, width, height, (Color){0, 0, 0, 180});

  int icon_pixel_size = 10;
  int prompt_panel_height = 16*icon_pixel_size + 20 + 80 + 40 + 40;

  int icon_x = (width - 16 * icon_pixel_size) / 2;
  int icon_y = ((height - prompt_panel_height) / 2) - icon_pixel_size;
  GuiDrawIcon(ICON_FILE_OPEN, icon_x, icon_y - icon_pixel_size, icon_pixel_size, WHITE);

  const char* import_prompt_text = "Import a 'project.json' file by either:";
  int import_prompt_fz = 30;
  int import_prompt_x  = (width - MeasureText(import_prompt_text, import_prompt_fz)) / 2;
  int import_prompt_y  = icon_y + 16 * icon_pixel_size;
  DrawText(import_prompt_text, import_prompt_x, import_prompt_y, import_prompt_fz, WHITE);

  const char* drag_n_drop_text = "Drag & drop";
  int drag_n_drop_fz = 30;
  int drag_n_drop_x  = (width - MeasureText(drag_n_drop_text, drag_n_drop_fz)) / 2;
  int drag_n_drop_y  = import_prompt_y + 80;
  DrawText(drag_n_drop_text, drag_n_drop_x, drag_n_drop_y, drag_n_drop_fz, WHITE);

  const char* or_text = "or";
  int or_fz = 25;
  int or_x  = (width - MeasureText(or_text, or_fz)) / 2;
  int or_y  = drag_n_drop_y + 40;
  DrawText(or_text, or_x, or_y, or_fz, WHITE);

  const char* ctrl_o_text = "CTRL/CMD+O to open file manager";
  int ctrl_o_fz = 30;
  int ctrl_o_x  = (width - MeasureText(ctrl_o_text, ctrl_o_fz)) / 2;
  int ctrl_o_y  = or_y + 40;
  DrawText(ctrl_o_text, ctrl_o_x, ctrl_o_y, ctrl_o_fz, WHITE);
}

void draw_framerate_thingy()
{
  DrawRectangle(0, 0, 270, 70, (Color){50, 50, 50, 180});
  DrawFPS(5, 5);
  DrawText(TextFormat("curr mem usage: %s", get_readable_mem_size(memu_get_curr_rss())), 5, 25, 20, LIME);
  DrawText(TextFormat("peak mem usage: %s", get_readable_mem_size(memu_get_peak_rss())), 5, 45, 20, LIME);
}

void draw_kohra(float *kohrotation, float kohra_speed, float kohra_scale, Camera3D camera, Texture2D kohra)
{
  *kohrotation += 8.0f * GetFrameTime() * kohra_speed;
  if (*kohrotation > 360.0f) *kohrotation = 0.0f;
  Vector3 rotations = { 0.0f, *kohrotation + 180.0f, -(*kohrotation) };
  Vector3 axes = { 0.0f, 1.0f, 1.0f };
  Vector3 translation = { 0.0f, 2.0f, 0.0f };
  Vector3 scale = Vector3Scale(Vector3One(), kohra_scale);
  BeginMode3D(camera);
    DrawKohraCube(kohra, Vector3Zero(),
                  KOHRA_SIZE, KOHRA_SIZE, KOHRA_SIZE,
                  rotations, axes, translation, scale, WHITE);
  EndMode3D();
}

void DrawKohraCube(Texture2D texture, Vector3 position,
                   float width, float height, float length,
                   Vector3 rotations, Vector3 axes,
                   Vector3 translation, Vector3 scale,
                   Color color)
{
    // Set desired texture to be enabled while drawing following vertex data
    rlSetTexture(texture.id);

    // Vertex data transformation can be defined with the commented lines,
    // but in this example we calculate the transformed vertex data directly when calling rlVertex3f()
    rlPushMatrix();
        // NOTE: Transformation is applied in inverse order (scale -> rotate -> translate)
        rlTranslatef(position.x + translation.x, position.y + translation.y, position.z + translation.z);
        rlRotatef(rotations.x, axes.x, 0.0f, 0.0f);
        rlRotatef(rotations.y, 0.0f, axes.y, 0.0f);
        rlRotatef(rotations.z, 0.0f, 0.0f, axes.z);
        rlScalef(scale.x, scale.y, scale.z);

        rlBegin(RL_QUADS);
            rlColor4ub(color.r, color.g, color.b, color.a);
            // Front Face
            rlNormal3f(0.0f, 0.0f, 1.0f);       // Normal Pointing Towards Viewer
            rlTexCoord2f(1.0f, 0.0f); rlVertex3f(-width/2, -height/2, length/2);  // Bottom Left Of The Texture and Quad
            rlTexCoord2f(0.0f, 0.0f); rlVertex3f( width/2, -height/2, length/2);  // Bottom Right Of The Texture and Quad
            rlTexCoord2f(0.0f, 1.0f); rlVertex3f( width/2,  height/2, length/2);  // Top Right Of The Texture and Quad
            rlTexCoord2f(1.0f, 1.0f); rlVertex3f(-width/2,  height/2, length/2);  // Top Left Of The Texture and Quad
            // Back Face
            rlNormal3f(0.0f, 0.0f, -1.0f);     // Normal Pointing Away From Viewer
            rlTexCoord2f(1.0f, 0.0f); rlVertex3f(-width/2, -height/2, -length/2);  // Bottom Right Of The Texture and Quad
            rlTexCoord2f(0.0f, 0.0f); rlVertex3f(-width/2,  height/2, -length/2);  // Top Right Of The Texture and Quad
            rlTexCoord2f(0.0f, 1.0f); rlVertex3f( width/2,  height/2, -length/2);  // Top Left Of The Texture and Quad
            rlTexCoord2f(1.0f, 1.0f); rlVertex3f( width/2, -height/2, -length/2);  // Bottom Left Of The Texture and Quad
            // Top Face
            rlNormal3f(0.0f, 1.0f, 0.0f);       // Normal Pointing Up
            rlTexCoord2f(1.0f, 0.0f); rlVertex3f(-width/2, height/2, -length/2);  // Top Left Of The Texture and Quad
            rlTexCoord2f(0.0f, 0.0f); rlVertex3f(-width/2, height/2,  length/2);  // Bottom Left Of The Texture and Quad
            rlTexCoord2f(0.0f, 1.0f); rlVertex3f( width/2, height/2,  length/2);  // Bottom Right Of The Texture and Quad
            rlTexCoord2f(1.0f, 1.0f); rlVertex3f( width/2, height/2, -length/2);  // Top Right Of The Texture and Quad
            // Bottom Face
            rlNormal3f(0.0f, -1.0f, 0.0f);     // Normal Pointing Down
            rlTexCoord2f(1.0f, 0.0f); rlVertex3f(-width/2, -height/2, -length/2);  // Top Right Of The Texture and Quad
            rlTexCoord2f(0.0f, 0.0f); rlVertex3f( width/2, -height/2, -length/2);  // Top Left Of The Texture and Quad
            rlTexCoord2f(0.0f, 1.0f); rlVertex3f( width/2, -height/2,  length/2);  // Bottom Left Of The Texture and Quad
            rlTexCoord2f(1.0f, 1.0f); rlVertex3f(-width/2, -height/2,  length/2);  // Bottom Right Of The Texture and Quad
            // Right face
            rlNormal3f(1.0f, 0.0f, 0.0f);       // Normal Pointing Right
            rlTexCoord2f(0.0f, 0.0f); rlVertex3f(width/2, -height/2, -length/2);  // Bottom Right Of The Texture and Quad
            rlTexCoord2f(0.0f, 1.0f); rlVertex3f(width/2,  height/2, -length/2);  // Top Right Of The Texture and Quad
            rlTexCoord2f(1.0f, 1.0f); rlVertex3f(width/2,  height/2,  length/2);  // Top Left Of The Texture and Quad
            rlTexCoord2f(1.0f, 0.0f); rlVertex3f(width/2, -height/2,  length/2);  // Bottom Left Of The Texture and Quad
            // Left Face
            rlNormal3f(-1.0f, 0.0f, 0.0f);    // Normal Pointing Left
            rlTexCoord2f(1.0f, 0.0f); rlVertex3f(-width/2, -height/2, -length/2);  // Bottom Left Of The Texture and Quad
            rlTexCoord2f(0.0f, 0.0f); rlVertex3f(-width/2, -height/2,  length/2);  // Bottom Right Of The Texture and Quad
            rlTexCoord2f(0.0f, 1.0f); rlVertex3f(-width/2,  height/2,  length/2);  // Top Right Of The Texture and Quad
            rlTexCoord2f(1.0f, 1.0f); rlVertex3f(-width/2,  height/2, -length/2);  // Top Left Of The Texture and Quad
        rlEnd();
    rlPopMatrix();

    rlSetTexture(0);
}

void DrawConnector(Vector3 start, Vector3 end, float thick, Color color)
{
  float half_thick = thick / 2;
  float dx = end.x - start.x;
  float dy = end.y - start.y;

  Vector2 left  = { -dy, dx }; left = Vector2Scale(Vector2Normalize(left), half_thick);
  Vector2 right = Vector2Scale(left, -1);

  rlBegin(RL_TRIANGLES);
    rlColor4ub(color.r, color.g, color.b, color.a);

    rlVertex3f(start.x + left.x , start.y + left.y , start.z);
    rlVertex3f(start.x + right.x, start.y + right.y, start.z);
    rlVertex3f(end.x   + left.x , end.y   + left.y , end.z  );

    rlVertex3f(start.x + right.x, start.y + right.y, start.z);
    rlVertex3f(end.x   + right.x, end.y   + right.y, end.z  );
    rlVertex3f(end.x   + left.x , end.y   + left.y , end.z  );
  rlEnd();
}

void DrawBeatline(float z_pos, float thick, Color color)
{
  float half_track_x = LANE_WIDTH * 2;
  float half_thick = thick / 2;

  rlBegin(RL_TRIANGLES);
    rlColor4ub(color.r, color.g, color.b, color.a);

    rlVertex3f(-half_track_x, 0.0f,  half_thick + z_pos);
    rlVertex3f( half_track_x, 0.0f,  half_thick + z_pos);
    rlVertex3f(-half_track_x, 0.0f, -half_thick + z_pos);

    rlVertex3f( half_track_x, 0.0f,  half_thick + z_pos);
    rlVertex3f( half_track_x, 0.0f, -half_thick + z_pos);
    rlVertex3f(-half_track_x, 0.0f, -half_thick + z_pos);
  rlEnd();
}
