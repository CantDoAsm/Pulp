// clang-format off
#include "coin.h"
#include "level.h"
#include "over.h"
#include <raylib.h>
#include <stdint.h>
#include <string.h>
#include "render.h"
#include "game.h"
#include "tile.h"
typedef uint8_t u8;
// clang-format on
// TODO: [x] Refactor level loading
// TODO: [x] Decouple Rendering
// TODO: [x] Re-design menus
// TODO: [x] Re-design map objects
// TODO: [ ] Improve Level design

// The messages of the signs are owned by the map, which is freed and
// reloaded whenever the level changes. Keeping a copy inside the game
// makes sure the text can never point to freed memory.
static void set_active_sign_text(Game *game, const char *text) {
  if (!text) {
    game->active_sign_text[0] = '\0';
    return;
  }
  strncpy(game->active_sign_text, text, SIGN_TEXT_MAX - 1);
  game->active_sign_text[SIGN_TEXT_MAX - 1] = '\0';
}

static void set_music_playing(Game *game, bool playing) {
  if (playing == game->music_playing)
    return;
  game->music_playing = playing;
  if (playing) {
    PlayMusicStream(game->track);
  } else {
    StopMusicStream(game->track);
  }
}

// The menu of the main screen, the save slots have to be chosen first
static Menu *get_main_menu(Game *game, Save *s) {
  if (s->slot == 0) {
    return &game->save_menu;
  }
  if (game->in_settings) {
    return &game->settings_menu;
  }
  return &game->main_menu;
}

static const char *get_main_menu_title(Game *game, Save *s) {
  if (s->slot == 0) {
    return "SELECT SAVE";
  }
  if (game->in_settings) {
    return "SETTINGS";
  }
  return "PULP";
}

static void main_menu_state(Game *game, Save *s) {
  MenuItemArg arg = {.state = &game->state,
                     .is_paused = 0,
                     .should_close = &game->should_close,
                     .config = &game->settings,
                     .settings_open = &game->in_settings};

  if (game->in_settings && IsKeyPressed(KEY_ESCAPE)) {
    // the escape key closes the settings menu
    game->in_settings = false;
  }

  Menu *active_menu = get_main_menu(game, s);
  update_menu(active_menu,
              &arg,
              s,
              NULL,
              (Vector2){0, 0},
              game->menu_select_sound);
  // the settings menu could have been opened or closed by the update
  active_menu = get_main_menu(game, s);
  if (active_menu == &game->settings_menu) {
    refresh_settings_menu(&game->settings_menu, &game->settings);
  }
  BeginDrawing();
  draw_menu(*active_menu,
            game->font,
            game->menu_background,
            get_main_menu_title(game, s));
  EndDrawing();
}

static bool apply_saved_state(Game *game, Save *s) {
  if (s->slot == 0) {
    return true;
  }

  if (s->current_level < 0 || s->current_level >= LEVEL_COUNT) {
    fprintf(stderr,
            "Invalid saved level %d in save slot %d\n",
            s->current_level,
            s->slot);
    return false;
  }

  Map *saved_map =
    load_map_from_file(game->levels[s->current_level].path);
  if (!saved_map) {
    fprintf(stderr,
            "Could not load level %d from save slot %d\n",
            s->current_level,
            s->slot);
    return false;
  }

  free_map(game->map);
  game->map = saved_map;
  game->p.coins = s->coins;
  game->current_level = s->current_level;
  game->p.dest_rec.x =
    game->levels[game->current_level].starting_pos.x;
  game->p.dest_rec.y =
    game->levels[game->current_level].starting_pos.y;
  set_active_sign_text(game, NULL);
  return true;
}

static const MapObj *
get_colliding_message_object(const Map *map, Rectangle player_rec) {
  for (size_t i = 0; i < map->object_count; ++i) {
    const MapObj *object = &map->objects[i];
    if (object->type == MO_SIGN && object->Sign.message
        && CheckCollisionRecs(player_rec, object->dest)) {
      return object;
    }
  }
  return NULL;
}  //
static void apply_platform_collision_x(Game *game) {
  for (size_t i = 0; i < game->map->object_count; ++i) {
    MapObj *object = &game->map->objects[i];
    if (object->type == MO_PLATFORM)
      apply_collision_x(&game->p, object->dest);
  }
}

static void apply_platform_collision_y(Game *game) {
  for (size_t i = 0; i < game->map->object_count; ++i) {
    MapObj *object = &game->map->objects[i];
    if (object->type == MO_PLATFORM)
      apply_collision_y(&game->p, object->dest);
  }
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
static void kill_player(Game *game) {
  if (!game->p.is_dead) {
    game->p.is_dead = true;
    if (game->p.sfx_on) {
      PlaySound(game->p.died_sound);
    }
  }
  game->gs = GS_OVER_FADE_OUT;
}
static void
gameplay_normal(Game *game, float dt, gameplay_state_t *state) {
  static bool debug_mode = false;
  if (debug_mode) {
    if (game->p.dest_rec.y >= 1000) {
      kill_player(game);
    }
    if (IsKeyDown(KEY_LEFT)) {
      game->p.dest_rec.x -= 300 * dt;
    }
    if (IsKeyDown(KEY_RIGHT)) {
      game->p.dest_rec.x += 300 * dt;
    }
    if (IsKeyDown(KEY_UP)) {
      game->p.dest_rec.y -= 300 * dt;
    }
  }
  if (IsKeyPressed(KEY_F3))
    debug_mode = !debug_mode;
  update_map_objects(game->map, dt);
  if (!debug_mode) {
    apply_dash(&game->p, dt);
    apply_gravity(&game->p, dt);
    apply_velocity_x(&game->p, dt);
  }
  game->p.left_col = 0;
  game->p.right_col = 0;
  set_active_sign_text(game, NULL);
  for (size_t i = 0; i < (game->map->width * game->map->height)
                           * game->map->layer_count;
       ++i) {
    Tile *cur_tile = &game->map->tiles[i];
    switch (cur_tile->layer) {

      case LR_FLAG:
        if (CheckCollisionRecs(player_hitbox(&game->p),
                               cur_tile->dest)) {
          *state = GS_FADE_OUT;
        }
        break;
      case LR_COINS:
        apply_coin_player_collision(&game->p, cur_tile);
        break;
      case LR_TILES:
        apply_collision_x(&game->p, cur_tile->dest);
        break;
      case LR_CHECKPT:
        if (CheckCollisionRecs(cur_tile->dest,
                               player_hitbox(&game->p))) {
          game->levels[game->current_level].starting_pos =
            (Vector2){cur_tile->dest.x, cur_tile->dest.y};
        }
        break;
        // ignored layers
      case LR_EMPTY:
      case LR_UNSEEN:
      case LR_PLANTS:
        break;
      case LR_HAZARDS:
        if (CheckCollisionRecs(player_hitbox(&game->p),
                               get_hazard_collision_rec(cur_tile))) {
          kill_player(game);
        }
        break;
    }
  }
  apply_platform_collision_x(game);
  const MapObj *message_object =
    get_colliding_message_object(game->map, player_hitbox(&game->p));
  if (message_object)
    set_active_sign_text(game, message_object->Sign.message);

  game->p.can_wall_jump = game->p.left_col || game->p.right_col;
  if (!debug_mode)
    apply_velocity_y(&game->p, dt);
  game->p.on_ground = 0;
  for (size_t i = 0; i < (game->map->width * game->map->height)
                           * game->map->layer_count;
       ++i) {
    if (game->map->tiles[i].layer == LR_TILES)
      apply_collision_y(&game->p, game->map->tiles[i].dest);
  }
  apply_platform_collision_y(game);
  update_camera(&game->camera, game->p.dest_rec, dt);
  update_player_animation(&game->p, dt);
  move_player(&game->p, dt);
}
static void gameplay_state(Game *game, Save *s) {
  float dt = GetFrameTime();
  if (IsKeyPressed(KEY_F3))
    toggle_player_hitbox_debug(&game->p);
  update_grass_shader(&game->grass_shader, dt);
  s->coins = game->p.coins;
  s->current_level = game->current_level;
  game->p.sfx_on = game->settings.sfx_on;
  int key_pause =
    (IsKeyPressed(KEY_ESCAPE)
     || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT));
  if (key_pause) {
    if (game->in_settings) {
      // the escape key closes the settings menu
      game->in_settings = false;
    } else {
      game->is_paused = !game->is_paused;
    }
  }
  if (game->is_paused) {
    MenuItemArg arg = {.is_paused = &game->is_paused,
                       .should_close = &game->should_close,
                       .config = &game->settings,
                       .settings_open = &game->in_settings};
    Menu *active_menu =
      game->in_settings ? &game->settings_menu : &game->pause_menu;
    update_menu(active_menu,
                &arg,
                s,
                &game->p,
                game->levels[game->current_level].starting_pos,
                game->menu_select_sound);
    if (game->in_settings) {
      refresh_settings_menu(&game->settings_menu, &game->settings);
    }

  } else {
    if (game->gs != GS_NORMAL) {
      // the sign text is only relevant while the player is actually
      // playing
      set_active_sign_text(game, NULL);
    }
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
                           .should_close = &game->should_close,
                           .config = &game->settings};
        if (!game->settings.death_menu) {
          // the death menu is disabled, the game restarts on its own
          Vector2 start =
            game->levels[game->current_level].starting_pos;
          restart_player(&game->p, start, &arg);
          break;
        }
        update_menu(&game->loss_menu,
                    &arg,
                    s,
                    &game->p,
                    game->levels[game->current_level].starting_pos,
                    game->menu_select_sound);
        break;
      }
      case GS_LOAD_LEVEL:
        if (!next_level(&game->current_level,
                        &game->map,
                        game->levels,
                        &game->gs,
                        &game->p,
                        s)) {
          game->should_close = true;
          return;
        }
        break;
      case GS_NORMAL:
        gameplay_normal(game, dt, &game->gs);
        break;
      default:
        fprintf(stderr, "Unknown game state value '%d'", game->gs);
        return;
    }
  }
  if (game->gs == GS_LOSS && game->settings.death_menu) {
    BeginDrawing();
    draw_menu(game->loss_menu,
              game->font,
              game->background_texture,
              "GAME OVER");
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
      (MenuItem){
        .text = "RESTART", .color = WHITE, .type = MI_RESTART},
      (MenuItem){.text = "EXIT", .color = WHITE, .type = MI_EXIT}}};
  while (!WindowShouldClose() && !game.should_close) {
    switch (game.state) {
      case ST_MAIN_MENU:
        main_menu_state(&game, &s);
        if (game.state == ST_GAMEPLAY) {
          game.alpha = 0;
          game.gs = GS_NORMAL;
        }
        break;
      case ST_GAMEPLAY:
        if (!game.save_loaded && s.slot != 0) {
          if (!apply_saved_state(&game, &s)) {
            game.should_close = true;
            break;
          }
          game.save_loaded = true;
        }
        gameplay_state(&game, &s);
        break;
      default:
        fprintf(stderr, "Invalid game state '%d' ", game.state);
        break;
    }
    // the music only plays while the gameplay is on
    set_music_playing(
      &game, game.state == ST_GAMEPLAY && game.settings.music_on);
    if (game.music_playing) {
      // keeps the stream buffer filled, has to be called every frame
      UpdateMusicStream(game.track);
    }
  }
  set_music_playing(&game, false);
  if (s.slot != 0) {
    // the progress of the slot is kept for the next session of the
    // game
    // save_progress(s);
  }
  free_game(&game);
}
