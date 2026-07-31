#include "camera.h"
#include <math.h>
#include <raylib.h>

void update_camera(Camera2D *cam, Rectangle target, float dt) {
  Vector2 target_pos = {target.x + target.width / 2.0f,
                        target.y + target.height / 2.0f};

  const float deadzone = 24.0f;
  const float follow_speed = 8.0f;

  float dx = target_pos.x - cam->target.x;
  float dy = target_pos.y - cam->target.y;

  if (fabsf(dx) > deadzone || fabsf(dy) > deadzone) {
    cam->target.x += dx * fminf(1.0f, follow_speed * dt);
    cam->target.y += dy * fminf(1.0f, follow_speed * dt);
  }

  cam->target.x = (int)(cam->target.x * cam->zoom) / cam->zoom;
  cam->target.y = (int)(cam->target.y * cam->zoom) / cam->zoom;

  cam->offset.x = (float)GetScreenWidth() / 2.0f;
  cam->offset.y = (float)GetScreenHeight() / 2.0f;
}
