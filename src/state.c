#include "state.h"
#include "camera.h"
#include "player.h"
#include "tile.h"
#include <raylib.h>
#include <stdio.h>

static void gameplay_state(Player *p, Map *map, Camera2D *camera,
                           Texture2D texture) {
  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    move_player(p);
    apply_gravity(p, dt);
    apply_velocity_x(p, dt);
    for (size_t i = 0; i < (map->width * map->height) * map->layer_count; ++i) {
      if (map->tiles[i].layer != LR_COINS)
        apply_collision_x(p, map->tiles[i].dest);
    }
    apply_velocity_y(p, dt);
    // apply_collision_y(&p, tile);
    for (size_t i = 0; i < (map->width * map->height) * map->layer_count; ++i) {
      if (map->tiles[i].layer != LR_COINS)
        apply_collision_y(p, map->tiles[i].dest);
    }
    update_camera(camera, p->dest_rec, dt);

    BeginDrawing();
    ClearBackground(SKYBLUE);
    BeginMode2D(*camera);
    draw_all_tiles(map, texture);
    draw_player(*p);
    EndMode2D();
    EndDrawing();
  }
}

void run_state(state_t state) {
  Player p = INIT_PLAYER;
  FILE *fp = fopen(ASSET("maps/foo.map"), "r");
  Map *map = load_map_from_file(fp);
  Camera2D camera = {.rotation = 0, .zoom = 2};
  Texture2D sprite_sheet = LoadTexture(ASSET("sprites/main_sheet.png"));
  switch (state) {
  case ST_MAIN_MENU:
    break;
  case ST_GAMEPLAY:
    gameplay_state(&p, map, &camera, sprite_sheet);
    break;
  default:
    fprintf(stderr, "error, unknown game state\n");
    return;
  }
  fclose(fp);
  free_map(map);
  UnloadTexture(sprite_sheet);
}
