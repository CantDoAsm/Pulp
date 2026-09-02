// clang-format off
#include "state.h"
#include "asset.h"
#include "camera.h"
#include "coin.h"
#include "hud.h"
#include "level.h"
#include "menu.h"
#include "sign.h"
#include "tile.h"
#include <raylib.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "res.h"
typedef uint8_t u8;
//TODO: redesign level 3 & 4 to fit the new tileset
// clang-format on
// TODO: Refactor level loading
typedef struct {
  Player p;
  bool is_paused;
  bool save_loaded;
  bool should_close;
  Map *map;
  int current_level;
  Level *levels;
  Gameplay_State gs;
  state_t state;
  Menu main_menu;
  Menu pause_menu;
  Camera2D camera;
  Texture2D sprite_sheet;
  RenderTexture2D target;
  Font font;
  const char *active_sign_text;
} Game;
bool init_game(Game *game) {
  Level *levels = malloc(sizeof(Level) * 4);
  if (!levels) {
    fprintf(stderr, "couldn't allocate levels!\n");
    return false;
  }
  levels[0] = (Level){
      .starting_pos = (Vector2){0, -30},
      .path = ASSET("maps/one.map"),
      .signs = {
          (Sign){0}, // filler to make array 1 indexed
          (Sign){.type = SI_JMP,
                 .text =
                     "Walking: Simplist Mechanic\n Press A/D To Move."}, // 1
          (Sign){.type = SI_JMP,
                 .text =  "Congrats!\nYou Completed The Tutorial\nTime To Game!"}, // 7
          (Sign){.type = SI_JMP,
                 .text = "Cut Short Jump:\nRelease Space Early\nFor Shorter "
                         "Jumps."}, // 5
          (Sign){.type = SI_JMP,
                 .text = "Jumping: Simple As Well\nSpace To Jump\nCut."
                         "Short Jump\nAre Supported"}, // 2
          (Sign){.type = SI_JMP,
                 .text =  "Dashing: Speed Bump\nPress L-Shift To Dash."}, // 3
          (Sign){.type = SI_JMP,
                 .text =  "Wall Jumps: Simple Here\nJust Jump While\nFacing The "
                         "Wall."}, // 4
          (Sign){
              .type = SI_JMP,
              .text =
                  "Dash+Wjmp\nDash After A Wall Jump\nFor Increased "
                         "Jumps."}, // 6
      }};
  levels[1] = (Level){
      .starting_pos = (Vector2){0, -30},
      .path = ASSET("maps/two.map"),
      .signs = {
          (Sign){0},
          (Sign){.type = SI_CJUMP,
                 .text = "You Can Jump 15ms\nAfter Falling From\n An Edge"}}};
  levels[2] = (Level){
      .starting_pos = (Vector2){0, -10},
      .path = ASSET("maps/three.map"),
  };
  levels[3] = (Level){
      .starting_pos = (Vector2){3, 3},
      .path = ASSET("maps/four.map"),
      .signs = {(Sign){0}, (Sign){.text = "Congrats!\nYou Completed The "
                                          "Demo\nThanks For Playing!"}}};
  *game = (Game){.current_level = 0,
                 .state = ST_MAIN_MENU,
                 .gs = GS_NORMAL,
                 .is_paused = false,
                 .save_loaded = false,
                 .should_close = false,
                 .main_menu = (Menu){.font_size = 32,
                                     .index = 0,
                                     .item_count = 2,
                                     .items = {(MenuItem){.text = "START",
                                                          .color = WHITE,
                                                          .type = MI_START},
                                               (MenuItem){
                                                   .text = "EXIT",
                                                   .color = WHITE,
                                                   .type = MI_EXIT,
                                               }}},
                 .pause_menu = (Menu){.font_size = 32,
                                      .index = 0,
                                      .item_count = 2,
                                      .items = {(MenuItem){.text = "CONTINUE",
                                                           .color = WHITE,
                                                           .type = MI_CONTINUE},
                                                (MenuItem){.text = "EXIT",
                                                           .color = WHITE,
                                                           .type = MI_EXIT}}},
                 .levels = levels,
                 .sprite_sheet = LoadTexture(ASSET("sprites/main_sheet.png")),
                 .camera = (Camera2D){.rotation = 0, .zoom = 1},
                 .p = INIT_PLAYER,
                 .map = load_map_from_file(ASSET("maps/foo.map")),
                 .font = GetFontDefault(),

                 .active_sign_text = NULL};

  SetTextureFilter(game->sprite_sheet, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.dash_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.jump_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.walk_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->font.texture, TEXTURE_FILTER_POINT);

  game->target = LoadRenderTexture(INTERNAL_WIDTH, INTERNAL_HEIGHT);
  SetTextureFilter(game->target.texture, TEXTURE_FILTER_POINT);

  return true;
}
void free_game(Game *game) {
  free_map(game->map);
  free(game->levels);
  UnloadTexture(game->sprite_sheet);
  UnloadTexture(game->p.texture);
  UnloadTexture(game->p.dash_texture);
  UnloadTexture(game->p.jump_texture);
  UnloadTexture(game->p.walk_texture);
  UnloadFont(game->font);
  UnloadRenderTexture(game->target);
}
static void apply_saved_state(Game *game, Save *s) {
  if (s->slot == 0) {
    return;
  }

  game->p.coins = s->coins;
  game->current_level = s->current_level;

  if (game->current_level >= 0 && game->current_level < LEVEL_COUNT) {
    free_map(game->map);
    game->map = load_map_from_file(game->levels[game->current_level].path);
    game->p.dest_rec.x = game->levels[game->current_level].starting_pos.x;
    game->p.dest_rec.y = game->levels[game->current_level].starting_pos.y;
  }
}

static void draw_game(Game *game, float alpha) {
  BeginTextureMode(game->target);
  ClearBackground(SKYBLUE);

  draw_coin_hud(&game->p, game->sprite_sheet, game->font);

  BeginMode2D(game->camera);
  draw_all_tiles(game->map, game->sprite_sheet);
  draw_player(game->p);
  if (game->active_sign_text) {
    draw_sign_text_box(game->active_sign_text, &game->p, 4, 12, game->font);
  }
  EndMode2D();

  DrawRectangleRec(
      (Rectangle){0, 0, (float)INTERNAL_WIDTH, (float)INTERNAL_HEIGHT},
      (Color){0, 0, 0, (u8)alpha});

  EndTextureMode();

  BeginDrawing();
  ClearBackground(BLACK);

  float scale_x = (float)GetScreenWidth() / INTERNAL_WIDTH;
  float scale_y = (float)GetScreenHeight() / INTERNAL_HEIGHT;
  float scale = fmaxf(scale_x, scale_y);

  Rectangle src = {0, 0, (float)game->target.texture.width,
                   -(float)game->target.texture.height};
  Rectangle dst = {0, 0, INTERNAL_WIDTH * scale, INTERNAL_HEIGHT * scale};

  DrawTexturePro(game->target.texture, src, dst, (Vector2){0, 0}, 0, WHITE);

  draw_pause_overlay(&game->pause_menu, game->is_paused);

  EndDrawing();
}
static void gameplay_normal(Game *game, float dt, Gameplay_State *state) {
  if (game->p.dest_rec.y >= 1000) {
    game->state = ST_LOSS;
  }
  apply_dash(&game->p);
  apply_gravity(&game->p, dt);
  apply_velocity_x(&game->p, dt);
  game->p.left_col = 0;
  game->p.right_col = 0;
  game->active_sign_text = NULL;
  for (size_t i = 0;
       i < (game->map->width * game->map->height) * game->map->layer_count;
       ++i) {
    switch (game->map->tiles[i].layer) {
    case LR_FLAG:
      if (CheckCollisionRecs(game->p.dest_rec, game->map->tiles[i].dest)) {
        *state = GS_FADE_OUT;
      }
      break;
    case LR_COINS:
      apply_coin_player_collision(&game->p, &game->map->tiles[i]);
      break;
    case LR_TILES:
      apply_collision_x(&game->p, game->map->tiles[i].dest);
      break;
    case LR_EMPTY:
      break;
    case LR_HAZARDS:
      if (CheckCollisionRecs(game->p.dest_rec, game->map->tiles[i].dest)) {
        game->state = ST_LOSS;
      }
      break;
    case LR_SIGNS:
      if (CheckCollisionRecs(game->p.dest_rec, game->map->tiles[i].dest)) {
        game->active_sign_text =
            game->levels[game->current_level]
                .signs[get_instance_index(LR_SIGNS, game->map, i)]
                .text;
      }
    }
  }

  game->p.can_wall_jump = game->p.left_col || game->p.right_col;
  apply_velocity_y(&game->p, dt);
  game->p.on_ground = 0;
  for (size_t i = 0;
       i < (game->map->width * game->map->height) * game->map->layer_count;
       ++i) {
    if (game->map->tiles[i].layer == LR_TILES)
      apply_collision_y(&game->p, game->map->tiles[i].dest);
  }
  update_camera(&game->camera, game->p.dest_rec, dt);
  draw_player_pro(&game->p, dt);
  move_player(&game->p, dt);
}
static void gameplay_state(Game *game, Save *s) {
  float dt = GetFrameTime();
  static float alpha = 0.0f;

  s->coins = game->p.coins;
  s->current_level = game->current_level;
  int key_pause = (IsKeyPressed(KEY_ESCAPE) ||
                   IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT));
  if (key_pause) {
    game->is_paused = !game->is_paused;
  }
  if (game->is_paused) {
    MenuItemArg arg = {.is_paused = &game->is_paused,
                       .should_close = &game->should_close};
    update_menu(&game->pause_menu, &arg, s, &game->p,
                game->levels[game->current_level].starting_pos);

  } else {
    switch (game->gs) {
    case GS_FADE_IN:
      fade_in(&alpha, dt, &game->gs);
      break;
    case GS_FADE_OUT:
      fade_out(&alpha, dt, &game->gs);
      break;
    case GS_LOAD_LEVEL:
      next_level(&game->current_level, &game->map, game->levels, &game->gs,
                 &game->p, s);
      break;
    case GS_NORMAL:
      gameplay_normal(game, dt, &game->gs);
      break;
    default:
      fprintf(stderr, "Unknown game state value '%d'", game->gs);
      return;
    }
  }
  draw_game(game, alpha);
}
static void loss_state(Game *game, Menu *loss_menu, Save *s) {
  MenuItemArg arg = {.is_paused = &game->is_paused,
                     .state = &game->state,
                     .should_close = &game->should_close};
  update_menu(loss_menu, &arg, s, &game->p,
              game->levels[game->current_level].starting_pos);
  BeginDrawing();
  draw_menu(*loss_menu, "GAME OVER");
  EndDrawing();
}
void run_game(void) {
  Game game;
  if (!init_game(&game)) {
    fprintf(stderr, "Game initalisation failed\n");
    return;
  }
  Save s = {0};
  Menu loss_menu = {
      .index = 0,
      .item_count = 2,
      .font_size = 64,
      .items = {
          (MenuItem){.text = "RESTART", .color = WHITE, .type = MI_RESTART},
          (MenuItem){.text = "EXIT", .color = WHITE, .type = MI_EXIT}}};
  while (!WindowShouldClose() && !game.should_close) {
    switch (game.state) {
    case ST_MAIN_MENU:
      main_menu_state(&game.state, &game.main_menu, &s, &game.should_close);
      break;
    case ST_GAMEPLAY:
      if (!game.save_loaded && s.slot != 0) {
        apply_saved_state(&game, &s);
        game.save_loaded = true;
      }
      gameplay_state(&game, &s);
      break;
    case ST_LOSS:
      loss_state(&game, &loss_menu, &s);
      break;
    default:
      fprintf(stderr, "Invalid game state '%d' ", game.state);
      break;
    }
  }
  free_game(&game);
}
