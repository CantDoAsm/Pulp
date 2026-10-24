#include "camera.h"
#include "res.h"

#include <math.h>
#include <raylib.h>
// clamp vals: x: 160, y:400
#define MIN_X 160
#define MAX_Y 400
void update_camera(Camera2D *cam, Rectangle target, float dt) {
  Vector2 target_pos = {target.x + target.width / 2.0f,
                        target.y + target.height / 2.0f};

  const float follow_speed = 8.0f;

  float dx = target_pos.x - cam->target.x;
  float dy = target_pos.y - cam->target.y;

  float lerp_factor = 1.0f - expf(-follow_speed * dt);
  cam->target.x += dx * lerp_factor;
  cam->target.y += dy * lerp_factor;

  cam->target.x = floorf(cam->target.x * cam->zoom) / cam->zoom;
  cam->target.y = (floorf(cam->target.y * cam->zoom) / cam->zoom);

  cam->offset.x = (float)INTERNAL_WIDTH / 2.0f;
  cam->offset.y = (float)INTERNAL_HEIGHT / 2.0f;
  // clamp values to map borders
  if (cam->target.x <= MIN_X) {
    cam->target.x = MIN_X;
  }
  if (cam->target.y >= MAX_Y) {
    cam->target.y = MAX_Y;
  }
}
