// TODO: fix left collision issue
// TODO: Add a game state
// TODO: Add a main menu
#include "asset.h"
#include "camera.h"
#include "player.h"
#include "tile.h"
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(1067, 600, "const char *title");
  MaximizeWindow();
  Player p = (Player){.dest_rec = {100, -100, 16, 16},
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
  FILE *fp = fopen(ASSET("maps/foo.map"), "r");
  Map *map = load_map_from_file(fp);
  Texture2D texture = LoadTexture(ASSET("sprites/main_sheet.png"));
  Camera2D cam = {.rotation = 0, .zoom = 2};
  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    move_player(&p);
    apply_gravity(&p, dt);
    apply_velocity_x(&p, dt);
    for (size_t i = 0; i < (map->width * map->height) * map->layer_count; ++i) {
      if (map->tiles[i].layer != LR_COINS)
        apply_collision_x(&p, map->tiles[i].dest);
    }
    apply_velocity_y(&p, dt);
    // apply_collision_y(&p, tile);
    for (size_t i = 0; i < (map->width * map->height) * map->layer_count; ++i) {
      if (map->tiles[i].layer != LR_COINS)
        apply_collision_y(&p, map->tiles[i].dest);
    }
    update_camera(&cam, p.dest_rec, dt);

    BeginDrawing();
    ClearBackground(SKYBLUE);
    BeginMode2D(cam);
    draw_all_tiles(map, texture);
    draw_player(p);
    DrawRectangleRec(tile, GREEN);
    EndMode2D();
    EndDrawing();
  }

  UnloadTexture(p.texture);
  free_map(map);
  CloseWindow();
  return 0;
}
