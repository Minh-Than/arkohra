#ifndef ASPECT_RATIO_H
#define ASPECT_RATIO_H

typedef enum {
  ASPECT_16_9 = 0,
  ASPECT_20_9 = 1,
  ASPECT_18_9 = 2,
  ASPECT_4_3  = 3,
  ASPECT_3_2  = 4,
} AspectRatio;

bool aspect_ratio_is_valid(AspectRatio ratio);
float aspect_ratio_get_height(float width, AspectRatio ratio);
float aspect_ratio_get_width(float height, AspectRatio ratio);

#endif //ASPECT_RATIO_H
