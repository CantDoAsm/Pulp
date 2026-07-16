#include "camera.h"
#include <raylib.h>

void update_camera(Camera2D *cam, Rectangle target, float dt) {
  Vector2 target_pos = {target.x + target.width / 2,
                        target.y + target.height / 2};

  cam->target.x += (target_pos.x - cam->target.x) * 2 * dt;
  cam->target.y += (target_pos.y - cam->target.y) * 2 * dt;
  // snappig to pixel perfecture
  // camam->target.x = (int)(cam->target.x * cam->zoom) / cam->zoom;
  // cam->target.y = (int)(cam->target.y * cam->zoom) / cam->zoom;

  cam->offset.x = ((float)GetScreenWidth() / 2.0f);
  cam->offset.y = ((float)GetScreenHeight() / 2.0f);
}
