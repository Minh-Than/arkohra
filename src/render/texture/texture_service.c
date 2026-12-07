#include "texture_service.h"
#include "raylib.h"

TextureGroup textures_init()
{
  Texture2D kohracube_texture = LoadTexture("resources/gameplay/kohar.png");
  SetTextureFilter(kohracube_texture, TEXTURE_FILTER_BILINEAR);

  return (TextureGroup){ .kohra = kohracube_texture };
}

void textures_unload(TextureGroup* texture_group)
{
  UnloadTexture(texture_group->kohra);
}
