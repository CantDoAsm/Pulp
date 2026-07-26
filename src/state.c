#include "state.h"
#include "camera.h"
#include "menu.h"
#include "player.h"
#include "tile.h"
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
static inline void start_action(state_t *current_state) {
  *current_state = ST_GAMEPLAY;
}
static inline void exit_action(state_t *st) {
  (void)st; // silence compiler
  exit(0);
}
static void main_menu_state(state_t *current_state, Menu *main_menu) {
  update_menu(main_menu, current_state);
  BeginDrawing();
  draw_menu(*main_menu, "GAME");
  EndDrawing();
}
static void gameplay_state(Player *p, Map *map, Camera2D *camera,
                           Texture2D texture) {
  float dt = GetFrameTime();
  move_player(p);
  apply_dash(p);
  apply_gravity(p, dt);
  apply_velocity_x(p, dt);
  for (size_t i = 0; i < (map->width * map->height) * map->layer_count; ++i) {
    if (map->tiles[i].layer == LR_TILES)
      apply_collision_x(p, map->tiles[i].dest);
  }
  apply_velocity_y(p, dt);
  for (size_t i = 0; i < (map->width * map->height) * map->layer_count; ++i) {
    if (map->tiles[i].layer == LR_TILES)
      apply_collision_y(p, map->tiles[i].dest);
  }
  update_camera(camera, p->dest_rec, dt);

  draw_player_pro(p, dt);

  BeginDrawing();
  ClearBackground(SKYBLUE);
  size_t coin_instances = count_layer_instances(LR_COINS, map);
  DrawText(TextFormat("%d", coin_instances), 0, 0, 32, BLACK);
  BeginMode2D(*camera);
  draw_all_tiles(map, texture);
  draw_player(*p);
  EndMode2D();
  EndDrawing();
}

void run_game(void) {
  state_t game_state = ST_MAIN_MENU;
  Menu main_menu = (Menu){
      .font_size = 32,
      .index = 0,
      .item_count = 2,
      .items = {
          (MenuItem){.text = "START", .color = WHITE, .action = start_action},
          (MenuItem){.text = "EXIT", .color = WHITE, .action = exit_action}}};
  Player p = INIT_PLAYER;
  Map *map = load_map_from_file(ASSET("maps/foo.map"));
  Camera2D camera = {.rotation = 0, .zoom = 4};
  Texture2D sprite_sheet = LoadTexture(ASSET("sprites/main_sheet.png"));

  while (!WindowShouldClose()) {
    switch (game_state) {
    case ST_MAIN_MENU:
      main_menu_state(&game_state, &main_menu);
      break;
    case ST_GAMEPLAY:
      gameplay_state(&p, map, &camera, sprite_sheet);
      break;
    default:
      fprintf(stderr, "Invalid game state '%d' ", game_state);
      return;
    }
  }
  free_map(map);

  if (sprite_sheet.id != 0) {
    UnloadTexture(sprite_sheet);
  }
  if (p.texture.id != 0) {
    UnloadTexture(p.texture);
  }
  if (p.walk_texture.id != 0) {
    UnloadTexture(p.walk_texture);
  }
  if (p.jump_texture.id != 0) {
    UnloadTexture(p.jump_texture);
  }
  if (p.dash_texture.id != 0) {
    UnloadTexture(p.dash_texture);
  }
}
