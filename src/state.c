// clang-format off
#include "asset.h"
#include "coin.h"
#include "level.h"
#include "over.h"
#include <raylib.h>
#include <stdlib.h>
#include <stdint.h>
#include "res.h"
#include "render.h"
#define BACKGROUND_COLOR \
(Color){134, 184, 248, 255}

typedef uint8_t u8;
// clang-format on
// TODO: [x] Refactor level loading
// TODO  [x]  Decouple Rendering
void free_game(Game *game);

bool init_game(Game *game) {
  Level *levels = malloc(sizeof(Level) * 4);
  if (!levels) {
    fprintf(stderr, "couldn't allocate levels!\n");
    return false;
  }
  levels[0] =
      (Level){.starting_pos = (Vector2){0, -30}, .path = ASSET("maps/one.map")};
  levels[1] =
      (Level){.starting_pos = (Vector2){0, -30}, .path = ASSET("maps/two.map")};
  levels[2] = (Level){
      .starting_pos = (Vector2){0, -10},
      .path = ASSET("maps/three.map"),
  };
  levels[3] =
      (Level){.starting_pos = (Vector2){3, 3}, .path = ASSET("maps/four.map")};
  *game = (Game){
      .alpha = 0,
      .current_level = 0,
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
      .background_texture = LoadTexture(ASSET("sprites/background.png")),
      .camera = (Camera2D){.rotation = 0, .zoom = 4},
      .p = INIT_PLAYER,
      .map = load_map_from_file(levels[0].path),
      .font = LoadFont(ASSET("fonts/font.fnt")),

      .active_sign_text = NULL,
  };
  init_grass_shader(&game->grass_shader);
  SetTextureFilter(game->sprite_sheet, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.dash_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.jump_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.walk_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->font.texture, TEXTURE_FILTER_POINT);

  game->target = LoadRenderTexture(INTERNAL_WIDTH, INTERNAL_HEIGHT);
  SetTextureFilter(game->target.texture, TEXTURE_FILTER_POINT);

  if (!game->map || !IsTextureValid(game->sprite_sheet) ||
      !IsTextureValid(game->background_texture) ||
      !IsTextureValid(game->p.texture) ||
      !IsTextureValid(game->p.walk_texture) ||
      !IsTextureValid(game->p.jump_texture) ||
      !IsTextureValid(game->p.dash_texture) ||
      !IsTextureValid(game->font.texture) ||
      !IsTextureValid(game->target.texture)) {
    fprintf(stderr, "Game resource initialisation failed\n");
    free_game(game);
    return false;
  }

  return true;
}
void free_game(Game *game) {
  free_map(game->map);
  free(game->levels);
  UnloadTexture(game->sprite_sheet);
  UnloadTexture(game->background_texture);
  UnloadTexture(game->p.texture);
  UnloadTexture(game->p.dash_texture);
  UnloadTexture(game->p.jump_texture);
  UnloadTexture(game->p.walk_texture);
  UnloadSound(game->p.jump_sound);
  UnloadSound(game->p.coin_sound);
  UnloadShader(game->grass_shader.shader);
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

static const MapObj *get_colliding_message_object(const Map *map,
                                                  Rectangle player_rec) {
  for (size_t i = 0; i < map->object_count; ++i) {
    const MapObj *object = &map->objects[i];
    if (object->message && CheckCollisionRecs(player_rec, object->dest)) {
      return object;
    }
  }
  return NULL;
}
static Rectangle get_hazard_collision_rec(const Tile *tile) {
  Rectangle collision = tile->dest;
  int sprite_index = (int)(tile->src.x / SPR_SIZE);

  switch (sprite_index) {
  case 15:
    collision.y += 10;
    collision.height = 6;
    break;
  case 16:
    collision.y += 8;
    collision.height = 8;
    break;
  default:
    break;
  }
  return collision;
}
static void gameplay_normal(Game *game, float dt, Gameplay_State *state) {
  if (game->p.dest_rec.y >= 1000) {
    game->gs = GS_OVER_FADE_OUT;
  }
  // update shader uniforms
  apply_dash(&game->p, dt);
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
    case LR_PLANTS:
      break;
    case LR_HAZARDS:
      if (CheckCollisionRecs(
              game->p.dest_rec, get_hazard_collision_rec(&game->map->tiles[i]))) {
        game->gs = GS_OVER_FADE_OUT;
      }
      break;
    }
  }
  const MapObj *message_object =
      get_colliding_message_object(game->map, game->p.dest_rec);
  if (message_object)
    game->active_sign_text = message_object->message;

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
  update_player_animation(&game->p, dt);
  move_player(&game->p, dt);
}
static void gameplay_state(Game *game, Save *s) {
  float dt = GetFrameTime();
  update_grass_shader(&game->grass_shader, dt);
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
      fade_in(&game->alpha, dt, &game->gs);
      break;
    case GS_FADE_OUT:
      fade_out(&game->alpha, dt, &game->gs);
      break;
    case GS_OVER_FADE_OUT:
      loss_fade_out(&game->alpha, dt, &game->gs);
      break;
    case GS_OVER_FADE_IN:
      loss_fade_in(&game->alpha, dt, &game->gs);
      break;
    case GS_LOSS: {
      MenuItemArg arg = {.gs = &game->gs,
                         .should_close = &game->should_close};
      update_menu(&game->loss_menu, &arg, s, &game->p,
                  game->levels[game->current_level].starting_pos);
      break;
    }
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
  if (game->gs == GS_LOSS) {
    BeginDrawing();
    draw_menu(game->loss_menu, "GAME OVER");
    EndDrawing();
  } else {
    draw_game(game);
  }
}
void run_game(void) {
  Game game;
  if (!init_game(&game)) {
    fprintf(stderr, "Game initalisation failed\n");
    return;
  }
  Save s = {0};
  game.loss_menu = (Menu){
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
      if (game.state == ST_GAMEPLAY) {
        game.alpha = 0;
        game.gs = GS_NORMAL;
      }
      break;
    case ST_GAMEPLAY:
      if (!game.save_loaded && s.slot != 0) {
        apply_saved_state(&game, &s);
        game.save_loaded = true;
      }
      gameplay_state(&game, &s);
      break;
    default:
      fprintf(stderr, "Invalid game state '%d' ", game.state);
      break;
    }
  }
  free_game(&game);
}
