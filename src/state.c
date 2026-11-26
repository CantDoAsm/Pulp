// clang-format off
#include "coin.h"
#include "level.h"
#include "over.h"
#include <math.h>
#include <raylib.h>
#include <stdint.h>
#include <string.h>
#include "render.h"
#include "game.h"
#include "res.h"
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

static void play_ending_music(Game *game) {
  if (game->music_playing) {
    StopMusicStream(game->levels[game->music_level].track);
    game->music_playing = false;
    game->music_level = -1;
  }
  if (game->music_fade_level >= 0) {
    StopMusicStream(game->levels[game->music_fade_level].track);
    game->music_fade_level = -1;
    game->music_fade_progress = 0.0f;
  }
  if (!game->ending_music_playing) {
    PlayMusicStream(game->ending_track);
    SetMusicVolume(game->ending_track, MUSIC_VOLUME);
    game->ending_music_playing = true;
  }
  game->music_fading_to_ending = false;
  game->ending_music_fade_progress = 0.0f;
}

static void set_music_playing(Game *game, bool playing, float dt) {
  if (!playing) {
    if (game->music_playing) {
      StopMusicStream(game->levels[game->music_level].track);
      game->music_playing = false;
      game->music_level = -1;
    }
    if (game->music_fade_level >= 0) {
      StopMusicStream(game->levels[game->music_fade_level].track);
      game->music_fade_level = -1;
      game->music_fade_progress = 0.0f;
    }
    if (game->ending_music_playing || game->music_fading_to_ending) {
      StopMusicStream(game->ending_track);
      game->ending_music_playing = false;
      game->music_fading_to_ending = false;
      game->ending_music_fade_progress = 0.0f;
      SetMusicVolume(game->ending_track, MUSIC_VOLUME);
    }
    return;
  }

  if (game->ending_phase == ENDING_FINISHED) {
    play_ending_music(game);
    return;
  }

  if (game->ending_music_playing)
    return;

  if (!game->music_playing) {
    game->music_level = game->current_level;
    PlayMusicStream(game->levels[game->music_level].track);
    SetMusicVolume(game->levels[game->music_level].track, MUSIC_VOLUME);
    game->music_playing = true;
  }

  if (game->current_level == LEVEL_COUNT - 1
      && game->p.dest_rec.x >= 4200.0f) {
    if (!game->music_fading_to_ending) {
      if (game->music_fade_level >= 0) {
        StopMusicStream(game->levels[game->music_fade_level].track);
        game->music_fade_level = -1;
        game->music_fade_progress = 0.0f;
        SetMusicVolume(game->levels[game->music_level].track,
                       MUSIC_VOLUME);
      }
      game->music_fading_to_ending = true;
      game->ending_music_fade_progress = 0.0f;
      PlayMusicStream(game->ending_track);
      SetMusicVolume(game->ending_track, 0.0f);
    }
    game->ending_music_fade_progress += dt / 0.75f;
    float progress = game->ending_music_fade_progress;
    if (progress >= 1.0f) {
      StopMusicStream(game->levels[game->music_level].track);
      game->music_playing = false;
      game->music_level = -1;
      game->music_fading_to_ending = false;
      game->ending_music_playing = true;
      SetMusicVolume(game->ending_track, MUSIC_VOLUME);
    } else {
      SetMusicVolume(game->levels[game->music_level].track,
                     MUSIC_VOLUME * (1.0f - progress));
      SetMusicVolume(game->ending_track, MUSIC_VOLUME * progress);
    }
    return;
  }

  if (game->music_fade_level >= 0
      && game->current_level != game->music_fade_level) {
    StopMusicStream(game->levels[game->music_fade_level].track);
    game->music_fade_level = -1;
    game->music_fade_progress = 0.0f;
    SetMusicVolume(game->levels[game->music_level].track, MUSIC_VOLUME);
  }

  if (game->music_fade_level < 0
      && game->music_level != game->current_level) {
    game->music_fade_level = game->current_level;
    game->music_fade_progress = 0.0f;
    PlayMusicStream(game->levels[game->music_fade_level].track);
    SetMusicVolume(game->levels[game->music_fade_level].track, 0.0f);
  }

  if (game->music_fade_level >= 0) {
    const float fade_duration = 0.75f;
    game->music_fade_progress += dt / fade_duration;
    if (game->music_fade_progress >= 1.0f) {
      StopMusicStream(game->levels[game->music_level].track);
      game->music_level = game->music_fade_level;
      game->music_fade_level = -1;
      game->music_fade_progress = 0.0f;
      SetMusicVolume(game->levels[game->music_level].track, MUSIC_VOLUME);
    } else {
      SetMusicVolume(game->levels[game->music_level].track,
                     MUSIC_VOLUME * (1.0f - game->music_fade_progress));
      SetMusicVolume(game->levels[game->music_fade_level].track,
                     MUSIC_VOLUME * game->music_fade_progress);
    }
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
  game->p.double_jump_unlocked = s->double_jump_unlocked;
  game->p.jumps = s->double_jump_unlocked ? 2 : 1;
  game->current_level = s->current_level;
  for (size_t i = 0; i < game->map->object_count; ++i) {
    MapObj *object = &game->map->objects[i];
    if (object->type == MO_FRUIT)
      object->Fruit.collected = s->double_jump_unlocked;
  }
  game->p.dest_rec.x =
    game->levels[game->current_level].starting_pos.x;
  game->p.dest_rec.y =
    game->levels[game->current_level].starting_pos.y;
  game->p.is_down = false;
  game->camera.target =
    (Vector2){game->p.dest_rec.x + game->p.dest_rec.width / 2.0f,
              game->p.dest_rec.y + game->p.dest_rec.height / 2.0f};
  game->camera.offset =
    (Vector2){INTERNAL_WIDTH / 2.0f, INTERNAL_HEIGHT / 2.0f};
  game->camera.zoom = CAMERA_ZOOM;
  if (s->finished) {
    game->ending_position =
      (Vector2){(float)s->ending_x, (float)s->ending_y};
    game->ending_eye_offset = (Vector2){0.0f, 0.0f};
    game->ending_phase = ENDING_FINISHED;
    game->camera.zoom = ENDING_CAMERA_ZOOM;
    game->camera.target =
      (Vector2){game->ending_position.x,
                game->ending_position.y
                  - game->ending_tree_texture.height / 2.0f};
  } else {
    game->ending_phase = ENDING_NONE;
  }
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

static void apply_platform_collision_y(Game *game,
                                       Rectangle previous_hitbox) {
  Rectangle hitbox = player_hitbox(&game->p);
  for (size_t i = 0; i < game->map->object_count; ++i) {
    MapObj *object = &game->map->objects[i];
    if (object->type != MO_PLATFORM)
      continue;

    Rectangle previous = object->Platform.frame_start;
    Rectangle current = object->dest;
    float overlap =
      fminf(hitbox.x + hitbox.width, current.x + current.width)
      - fmaxf(hitbox.x, current.x);
    if (overlap <= 0.0f)
      continue;

    float relative_y = game->p.vel.y - object->Platform.velocity.y;
    float previous_bottom =
      previous_hitbox.y + previous_hitbox.height;
    float current_bottom = hitbox.y + hitbox.height;
    bool crossed_top =
      previous_bottom <= previous.y + 0.01f
      && current_bottom >= current.y - 0.01f;
    bool crossed_bottom =
      previous_hitbox.y >= previous.y + previous.height - 0.01f
      && hitbox.y <= current.y + current.height + 0.01f;
    if (relative_y > 0.0f && crossed_top) {
      game->p.dest_rec.y =
        current.y - PLAYER_HITBOX_OFFSET_Y - PLAYER_HITBOX_HEIGHT;
      game->p.jumps = game->p.double_jump_unlocked ? 2 : 1;
      game->p.on_ground = 1;
      game->p.can_wall_jump = 1;
      game->p.vel.y = 0.0f;
      hitbox = player_hitbox(&game->p);
    } else if (relative_y < 0.0f && crossed_bottom) {
      game->p.dest_rec.y =
        current.y + current.height - PLAYER_HITBOX_OFFSET_Y;
      game->p.vel.y = 0.0f;
      hitbox = player_hitbox(&game->p);
    }
  }
}

static bool carry_player_with_platform(Game *game) {
  Player *player = &game->p;
  if (!player->on_ground || player->vel.y < 0.0f)
    return false;

  Rectangle hitbox = player_hitbox(player);
  float bottom = hitbox.y + hitbox.height;
  MapObj *support = NULL;
  float support_overlap = 0.0f;
  for (size_t i = 0; i < game->map->object_count; ++i) {
    MapObj *object = &game->map->objects[i];
    if (object->type != MO_PLATFORM)
      continue;

    Rectangle previous = object->Platform.frame_start;
    if (fabsf(bottom - previous.y) > 1.0f)
      continue;
    float overlap =
      fminf(hitbox.x + hitbox.width, previous.x + previous.width)
      - fmaxf(hitbox.x, previous.x);
    if (overlap > support_overlap) {
      support = object;
      support_overlap = overlap;
    }
  }

  if (support) {
    player->dest_rec.x +=
      support->dest.x - support->Platform.frame_start.x;
    player->dest_rec.y =
      support->dest.y - PLAYER_HITBOX_OFFSET_Y
      - PLAYER_HITBOX_HEIGHT;
    player->vel.y = 0.0f;
    return true;
  }
  return false;
}

static bool player_on_platform(const Game *game) {
  Rectangle hitbox = player_hitbox(&game->p);
  float bottom = hitbox.y + hitbox.height;
  for (size_t i = 0; i < game->map->object_count; ++i) {
    const MapObj *object = &game->map->objects[i];
    if (object->type != MO_PLATFORM
        || fabsf(bottom - object->dest.y) > 0.01f) {
      continue;
    }

    float overlap =
      fminf(hitbox.x + hitbox.width, object->dest.x + object->dest.width)
      - fmaxf(hitbox.x, object->dest.x);
    if (overlap > 0.0f)
      return true;
  }
  return false;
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
gameplay_normal(Game *game,
                Save *save,
                float dt,
                gameplay_state_t *state) {
  static bool debug_mode = false;
  if (game->p.is_down)
    return;

  if (game->p.dest_rec.y >= 1000) {
    kill_player(game);
  }
  if (debug_mode) {
    printf("x: %f, y: %f", game->p.dest_rec.x, game->p.dest_rec.y);
    if (IsKeyDown(KEY_LEFT)) {
      game->p.dest_rec.x -= 300 * dt;
    }
    if (IsKeyDown(KEY_RIGHT)) {
      game->p.dest_rec.x += 300 * dt;
    }
    if (IsKeyDown(KEY_UP)) {
      game->p.dest_rec.y -= 300 * dt;
    }
    if (IsKeyDown(KEY_DOWN)) {
      game->p.dest_rec.y += 300 * dt;
    }
    
  }
  if (IsKeyPressed(KEY_F3))
    debug_mode = !debug_mode;
  update_map_objects(game->map, dt);
  bool carried_by_platform = carry_player_with_platform(game);
  if (!debug_mode) {
    apply_dash(&game->p, dt);
    if (!carried_by_platform)
      apply_gravity(&game->p, dt);
    apply_velocity_x(&game->p, dt);
  }
  if (game->current_level == LEVEL_COUNT - 1
      && game->p.dest_rec.x >= 4726.0f) {
    game->p.is_down = true;
    game->p.is_dashing = false;
    game->p.vel = (Vector2){0.0f, 0.0f};
    game->ending_phase = ENDING_SINK;
    game->ending_timer = 0.0f;
    game->ending_eye_offset = (Vector2){0.0f, 0.0f};
    game->ending_position =
      (Vector2){game->p.dest_rec.x + game->p.dest_rec.width / 2.0f,
                game->p.dest_rec.y + game->p.dest_rec.height};
    set_active_sign_text(game, NULL);
    update_camera(&game->camera, game->p.dest_rec, dt);
    return;
  }

  game->p.left_col = 0;
  game->p.right_col = 0;
  set_active_sign_text(game, NULL);
  Rectangle player_rec = player_hitbox(&game->p);
  for (size_t i = 0; i < game->map->object_count; ++i) {
    MapObj *object = &game->map->objects[i];
    if (object->type != MO_FRUIT || object->Fruit.collected
        || !CheckCollisionRecs(player_rec, object->dest)) {
      continue;
    }

    object->Fruit.collected = true;
    game->p.double_jump_unlocked = true;
    game->p.jumps =
      game->p.on_ground ? 2 : (game->p.jumps < 1 ? 1 : 2);
    game->double_jump_notification_timer = 1.0f;
    if (game->p.sfx_on)
      PlaySound(game->fruit_pickup_sound);
    save->double_jump_unlocked = true;
    if (save->slot != 0 && !save_progress(*save)) {
      fprintf(stderr,
              "Could not save double-jump unlock for save slot %d\n",
              save->slot);
    }
  }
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
  Rectangle previous_y_hitbox = player_hitbox(&game->p);
  if (!debug_mode && !carried_by_platform)
    apply_velocity_y(&game->p, dt);
  game->p.on_ground = 0;
  for (size_t i = 0; i < (game->map->width * game->map->height)
                           * game->map->layer_count;
       ++i) {
    if (game->map->tiles[i].layer == LR_TILES)
      apply_collision_y(&game->p, game->map->tiles[i].dest);
  }
  if (!carried_by_platform)
    apply_platform_collision_y(game, previous_y_hitbox);
  if (carried_by_platform && player_on_platform(game)) {
    game->p.on_ground = 1;
    game->p.vel.y = 0.0f;
  }
  update_camera(&game->camera, game->p.dest_rec, dt);
  update_player_animation(&game->p, dt);
  move_player(&game->p, dt);
}

static Vector2 get_internal_mouse_position(void) {
  float scale_x = (float)GetScreenWidth() / INTERNAL_WIDTH;
  float scale_y = (float)GetScreenHeight() / INTERNAL_HEIGHT;
  float scale = fmaxf(scale_x, scale_y);
  Vector2 mouse = GetMousePosition();
  return (Vector2){
    (mouse.x - ((float)GetScreenWidth() - INTERNAL_WIDTH * scale) / 2.0f)
      / scale,
    (mouse.y - ((float)GetScreenHeight() - INTERNAL_HEIGHT * scale) / 2.0f)
      / scale,
  };
}

static void update_ending_eyes(Game *game, float dt) {
  Vector2 mouse =
    GetScreenToWorld2D(get_internal_mouse_position(), game->camera);
  Vector2 eye_center =
    (Vector2){game->ending_position.x,
              game->ending_position.y
                - game->ending_tree_texture.height * 0.68f};
  Vector2 toward_mouse =
    (Vector2){mouse.x - eye_center.x, mouse.y - eye_center.y};
  float distance = sqrtf(toward_mouse.x * toward_mouse.x
                         + toward_mouse.y * toward_mouse.y);
  Vector2 target = {0.0f, 0.0f};
  if (distance < 600.0f && distance > 0.001f) {
    target = (Vector2){toward_mouse.x / distance * 3.0f,
                       toward_mouse.y / distance * 3.0f};
  }
  float follow = 1.0f - expf(-12.0f * dt);
  game->ending_eye_offset.x +=
    (target.x - game->ending_eye_offset.x) * follow;
  game->ending_eye_offset.y +=
    (target.y - game->ending_eye_offset.y) * follow;
}

static bool update_ending(Game *game, Save *save, float dt) {
  game->ending_timer += dt;
  switch (game->ending_phase) {
    case ENDING_SINK: {
      const float duration = 2.5f;
      float progress = game->ending_timer / duration;
      if (progress >= 1.0f) {
        game->ending_phase = ENDING_TREE;
        game->ending_timer = 0.0f;
        game->p.dest_rec.y =
          game->ending_position.y - game->p.dest_rec.height + 12.0f;
        game->camera.zoom = ENDING_CAMERA_ZOOM;
        game->camera.target =
          (Vector2){game->ending_position.x,
                    game->ending_position.y
                      - game->ending_tree_texture.height / 2.0f};
        break;
      }
      game->p.dest_rec.y =
        game->ending_position.y - game->p.dest_rec.height
        + 12.0f * progress;
      break;
    }
    case ENDING_TREE:
      if (game->ending_timer >= 2.5f) {
        game->ending_phase = ENDING_CREDITS;
        game->ending_timer = 0.0f;
      }
      break;
    case ENDING_CREDITS: {
      float credits_y =
        INTERNAL_HEIGHT - game->ending_timer * ENDING_CREDITS_SPEED;
      if (credits_y + ENDING_CREDITS_CONTENT_HEIGHT < 0.0f) {
        save->finished = true;
        save->ending_x = (int)lroundf(game->ending_position.x);
        save->ending_y = (int)lroundf(game->ending_position.y);
        if (!save_progress(*save)) {
          fprintf(stderr,
                  "Could not save completion for save slot %d\n",
                  save->slot);
        }
        save->slot = 0;
        game->save_menu.index = 0;
        game->save_loaded = false;
        game->p.is_down = false;
        game->ending_timer = 0.0f;
        game->ending_eye_offset = (Vector2){0.0f, 0.0f};
        game->camera.zoom = CAMERA_ZOOM;
        game->ending_phase = ENDING_NONE;
        game->state = ST_MAIN_MENU;
        return true;
      }
      break;
    }
    case ENDING_FINISHED:
      update_ending_eyes(game, dt);
      break;
    case ENDING_NONE:
      break;
  }
  return false;
}

static void gameplay_state(Game *game, Save *s) {
  float dt = GetFrameTime();
  if (game->double_jump_notification_timer > 0.0f) {
    game->double_jump_notification_timer -= dt;
    if (game->double_jump_notification_timer < 0.0f)
      game->double_jump_notification_timer = 0.0f;
  }
  if (game->ending_phase == ENDING_NONE && IsKeyPressed(KEY_F3))
    toggle_player_hitbox_debug(&game->p);
  update_grass_shader(&game->grass_shader, dt);
  s->coins = game->p.coins;
  s->current_level = game->current_level;
  game->p.sfx_on = game->settings.sfx_on;
  int key_pause =
    game->ending_phase == ENDING_NONE
    && (IsKeyPressed(KEY_ESCAPE)
        || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT));
  if (key_pause) {
    if (game->in_settings) {
      // the escape key closes the settings menu
      game->in_settings = false;
    } else {
      game->is_paused = !game->is_paused;
    }
  }
  if (game->ending_phase != ENDING_NONE) {
    if (update_ending(game, s, dt))
      return;
  } else if (game->is_paused) {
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
        gameplay_normal(game, s, dt, &game->gs);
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
      &game,
      game.state == ST_GAMEPLAY && game.settings.music_on,
      GetFrameTime());
    if (game.music_playing) {
      // keeps the stream buffer filled, has to be called every frame
      UpdateMusicStream(game.levels[game.music_level].track);
      if (game.music_fade_level >= 0) {
        UpdateMusicStream(game.levels[game.music_fade_level].track);
      }
    }
    if (game.ending_music_playing || game.music_fading_to_ending)
      UpdateMusicStream(game.ending_track);
  }
  set_music_playing(&game, false, 0.0f);
  if (s.slot != 0) {
    // the progress of the slot is kept for the next session of the
    // game
    // save_progress(s);
  }
  free_game(&game);
}
