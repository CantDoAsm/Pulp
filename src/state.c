#include "state.h"
#include "asset.h"
#include "camera.h"
#include "level.h"
#include "menu.h"
#include "player.h"
#include "tile.h"
#include <raylib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
// TODO: refactor the code to take Game struct as argument and break down the
// gameplay_state function

static void draw_game(Game *game, float alpha) {

  BeginDrawing();
  if (game->is_paused) {
    draw_menu(*game->pause_menu, "PAUSED");
  }
  ClearBackground(SKYBLUE);
  size_t coin_instances = count_layer_instances(LR_COINS, game->map);
  DrawText(TextFormat("%d", coin_instances), 0, 0, 32, BLACK);
  BeginMode2D(game->camera);
  draw_all_tiles(game->map, game->sprite_sheet);
  draw_player(game->p);
  EndMode2D();

  DrawRectangleRec(
      (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
      (Color){0, 0, 0, (unsigned char)alpha});

  EndDrawing();
}
static void gameplay_normal(Game *game, float dt, Gameplay_State *state) {

  move_player(&game->p);
  apply_dash(&game->p);
  apply_gravity(&game->p, dt);
  apply_velocity_x(&game->p, dt);
  for (size_t i = 0;
       i < (game->map->width * game->map->height) * game->map->layer_count;
       ++i) {
    if (game->map->tiles[i].layer == LR_FLAG) {
      if (CheckCollisionRecs(game->p.dest_rec, game->map->tiles[i].dest)) {
        *state = GS_FADE_OUT;
      }
    }
    if (game->map->tiles[i].layer == LR_TILES)
      apply_collision_x(&game->p, game->map->tiles[i].dest);
  }
  apply_velocity_y(&game->p, dt);
  for (size_t i = 0;
       i < (game->map->width * game->map->height) * game->map->layer_count;
       ++i) {
    if (game->map->tiles[i].layer == LR_TILES)
      apply_collision_y(&game->p, game->map->tiles[i].dest);
  }
  update_camera(&game->camera, game->p.dest_rec, dt);

  draw_player_pro(&game->p, dt);
}
static void gameplay_state(Game *game) {

  float dt = GetFrameTime();

  static float alpha = 0.0f;
  static Gameplay_State state = GS_NORMAL;

  int key_pause = (IsKeyPressed(KEY_ESCAPE) ||
                   IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT));
  if (key_pause) {
    game->is_paused = !game->is_paused;
  }
  if (game->is_paused) {
    update_pause_menu(game->pause_menu, &game->is_paused);

  } else {
    switch (state) {
    case GS_FADE_IN:
      fade_in(&alpha, dt, &state);
      break;
    case GS_FADE_OUT:
      fade_out(&alpha, dt, &state);
      break;
    case GS_LOAD_LEVEL:
      next_level(&game->current_level, &game->map, game->levels, &state,
                 &game->p);
      break;
    case GS_NORMAL:
      gameplay_normal(game, dt, &state);
      break;
    default:
      fprintf(stderr, "Unknown game state value '%d'", state);
      return;
    }
  }
  draw_game(game, alpha);
}

void run_game(void) {
  Menu main_menu = (Menu){
      .font_size = 32,
      .index = 0,
      .item_count = 2,
      .items = {
          (MenuItem){.text = "START", .color = WHITE, .action = start_action},
          (MenuItem){.text = "EXIT", .color = WHITE, .action = exit_action}}};
  Menu pause_menu = (Menu){
      .font_size = 32,
      .index = 0,
      .item_count = 2,
      .items = {
          (MenuItem){
              .text = "CONTINUE", .color = WHITE, .action = start_action},
          (MenuItem){.text = "EXIT", .color = WHITE, .action = exit_action}}};
  Level levels[] = {
      (Level){.starting_pos = (Vector2){30, -30},
              .path = ASSET("maps/foo.map")},
      (Level){.starting_pos = (Vector2){90, -30},
              .path = ASSET("maps/two.map")},
  };
  Game game = {.current_level = 0,
               .state = ST_MAIN_MENU,
               .gs = GS_NORMAL,
               .is_paused = false,
               .main_menu = &main_menu,
               .pause_menu = &pause_menu,
               .levels = levels,
               .sprite_sheet = LoadTexture(ASSET("sprites/main_sheet.png")),
               .camera = (Camera2D){.rotation = 0, .zoom = 4},
               .p = INIT_PLAYER,
               .map = load_map_from_file(ASSET("maps/foo.map"))};
  while (!WindowShouldClose()) {
    switch (game.state) {
    case ST_MAIN_MENU:
      main_menu_state(&game.state, game.main_menu);
      break;
    case ST_GAMEPLAY:
      gameplay_state(&game);
      break;
    default:
      fprintf(stderr, "Invalid game state '%d' ", game.state);
      return;
    }
  }
  free_map(game.map);

  if (game.sprite_sheet.id != 0) {
    UnloadTexture(game.sprite_sheet);
  }
  if (game.p.texture.id != 0) {
    UnloadTexture(game.p.texture);
  }
  if (game.p.walk_texture.id != 0) {
    UnloadTexture(game.p.walk_texture);
  }
  if (game.p.jump_texture.id != 0) {
    UnloadTexture(game.p.jump_texture);
  }
  if (game.p.dash_texture.id != 0) {
    UnloadTexture(game.p.dash_texture);
  }
}
