#include "state.h"
#include "camera.h"
#include "level.h"
#include "menu.h"
#include "player.h"
#include "tile.h"
#include <raylib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#define update_pause_menu(m, is_paused)                                        \
  do {                                                                         \
    int gamepad_next =                                                         \
        (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) >= 0.5f ||             \
         IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN));            \
    int gamepad_enter =                                                        \
        IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);                \
    if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN) || gamepad_next) {       \
      m->index = (m->index + 1) % m->item_count;                               \
    }                                                                          \
    if (IsKeyPressed(KEY_ENTER) || gamepad_enter) {                            \
      if (m->index == 0)                                                       \
        *is_paused = false;                                                    \
      else if (m->index == 1)                                                  \
        exit(0);                                                               \
    }                                                                          \
  } while (0)
static inline void start_action(state_t *current_state) {
  *current_state = ST_GAMEPLAY;
}
static inline void exit_action(state_t *st) {
  (void)st; // silence compiler
  exit(0);
}
static inline void continue_action(bool *is_paused) { *is_paused = false; }

static void main_menu_state(state_t *current_state, Menu *main_menu) {
  update_menu(main_menu, current_state);
  BeginDrawing();
  draw_menu(*main_menu, "GAME");
  EndDrawing();
}
static void gameplay_state(Player *p, Map **map, Camera2D *camera,
                           Texture2D texture, Menu *pause_menu, bool *is_paused,
                           int *current_level, Level *levels) {

  float dt = GetFrameTime();

  static float alpha = 0.0f;
  static Gameplay_State state = GS_NORMAL;

  int key_pause = (IsKeyPressed(KEY_ESCAPE) ||
                   IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT));
  if (key_pause) {
    *is_paused = !(*is_paused);
  }
  if (*is_paused) {
    update_pause_menu(pause_menu, is_paused);

  } else {
    switch (state) {
    case GS_FADE_IN:
      fade_in(&alpha, dt, &state);
      break;
    case GS_FADE_OUT:
      fade_out(&alpha, dt, &state);
      break;
    case GS_LOAD_LEVEL:
      next_level(current_level, map, levels, &state, p);
      break;
    case GS_NORMAL:
      move_player(p);
      apply_dash(p);
      apply_gravity(p, dt);
      apply_velocity_x(p, dt);
      for (size_t i = 0; i < ((*map)->width * (*map)->height) * (*map)->layer_count;
           ++i) {
        if ((*map)->tiles[i].layer == LR_FLAG) {
          if (CheckCollisionRecs(p->dest_rec, (*map)->tiles[i].dest)) {
            state = GS_FADE_OUT;
          }
        }
        if ((*map)->tiles[i].layer == LR_TILES)
          apply_collision_x(p, (*map)->tiles[i].dest);
      }
      apply_velocity_y(p, dt);
      for (size_t i = 0; i < ((*map)->width * (*map)->height) * (*map)->layer_count;
           ++i) {
        if ((*map)->tiles[i].layer == LR_TILES)
          apply_collision_y(p, (*map)->tiles[i].dest);
      }
      update_camera(camera, p->dest_rec, dt);

      draw_player_pro(p, dt);
      break;
    default:
      fprintf(stderr, "Unknown game state value '%d'", state);
      return;
    }
  }

  BeginDrawing();
  if (*is_paused) {
    draw_menu(*pause_menu, "PAUSED");
  }
  ClearBackground(SKYBLUE);
  size_t coin_instances = count_layer_instances(LR_COINS, (*map));
  DrawText(TextFormat("%d", coin_instances), 0, 0, 32, BLACK);
  BeginMode2D(*camera);
  draw_all_tiles((*map), texture);
  draw_player(*p);
  EndMode2D();

  DrawRectangleRec(
      (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
      (Color){0, 0, 0, (unsigned char)alpha});

  EndDrawing();
}

void run_game(void) {
  state_t game_state = ST_MAIN_MENU;
  int current_level = 0; // levels are zero-indexed
  Player p = INIT_PLAYER;
  bool is_paused = false;
  Map *map = load_map_from_file(ASSET("maps/foo.map"));
  Camera2D camera = {.rotation = 0, .zoom = 4};
  Texture2D sprite_sheet = LoadTexture(ASSET("sprites/main_sheet.png"));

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
  while (!WindowShouldClose()) {
    switch (game_state) {
    case ST_MAIN_MENU:
      main_menu_state(&game_state, &main_menu);
      break;
    case ST_GAMEPLAY:
      gameplay_state(&p, &map, &camera, sprite_sheet, &pause_menu, &is_paused,
                     &current_level, levels);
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
