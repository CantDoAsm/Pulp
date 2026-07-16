#include "player.h"
#include <raylib.h>
int main(void) {
  InitWindow(1067, 600, "const char *title");
  Player p = (Player){.dest_rec = {100, 100, 16, 16},
                      .src_rec = {0, 0, 16, 16},
                      .vel = {0, 0},
                      .spd = {200, 200},
                      .direction = 1,
                      .texture = LoadTexture("player.png")};
  Rectangle tile = {
      .x = 250,
      .y = 250,
      .width = 16,
      .height = 16,
  };
  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    move_player(&p);
    apply_gravity(&p, dt);
    apply_velocity_x(&p, dt);
    apply_colision_x(&p, tile);
    apply_velocity_y(&p, dt);
    apply_collision_y(&p, tile);
    BeginDrawing();
    ClearBackground(BLACK);
    draw_player(p);
    DrawRectangleRec(tile, GREEN);
    EndDrawing();
  }

  UnloadTexture(p.texture);
  CloseWindow();
  return 0;
}
