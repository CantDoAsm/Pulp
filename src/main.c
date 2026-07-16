#include "asset.h"
#include "camera.h"
#include "player.h"
#include <raylib.h>

int main(void) {
  InitWindow(1067, 600, "const char *title");
  Player p = (Player){.dest_rec = {100, 100, 16, 16},
                      .src_rec = {0, 0, 16, 16},
                      .vel = {0, 0},
                      .spd = {200, 200},
                      .direction = 1,
                      .texture = LoadTexture(ASSET("sprites/player.png"))};
  Rectangle tile = {
      .x = 100,
      .y = 250,
      .width = 16,
      .height = 16,
  };
  Camera2D cam = {0};
  cam.rotation = 0;
  cam.zoom = 2;
  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    move_player(&p);
    apply_gravity(&p, dt);
    apply_velocity_x(&p, dt);
    apply_colision_x(&p, tile);
    apply_velocity_y(&p, dt);
    apply_collision_y(&p, tile);
    update_camera(&cam, p.dest_rec, dt);
    BeginDrawing();
    ClearBackground(BLACK);
    BeginMode2D(cam);
    draw_player(p);
    DrawRectangleRec(tile, GREEN);
    EndMode2D();
    EndDrawing();
  }

  UnloadTexture(p.texture);
  CloseWindow();
  return 0;
}
