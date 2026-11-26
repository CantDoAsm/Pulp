#include "hud.h"
#include "player.h"
#include "render.h"
#include "res.h"
#include "tile.h"

#include <math.h>
#include <stdint.h>
typedef uint8_t u8;

static void draw_ending_credits(const Game *game) {
  static const struct {
    const char *part;
    const char *maker;
  } credits[] = {
    {"GAME DESIGN", "CORVUS"},
    {"PROGRAMMING", "CORVUS + AI (PER COMMIT)"},
    {"ORIGINAL ART", "CORVUS"},
    {"MUSIC (LEVELS 1-3)", "ABSTRACTION"},
    {"MUSIC (LEVEL 4)", "LUIS ZUNO (@ANSIMUZ)"},
    {"RAYLIB", "RAYSAN + CONTRIBUTORS"},
  };
  const float title_size = 44.0f;
  const float line_size = 24.0f;
  float y = INTERNAL_HEIGHT - game->ending_timer
                              * ENDING_CREDITS_SPEED;
  DrawRectangle(24, 0, 680, (int)INTERNAL_HEIGHT, (Color){0, 0, 0, 160});
  DrawTextEx(game->font,
             "CREDITS",
             (Vector2){64.0f, y},
             title_size,
             1.0f,
             GOLD);
  y += 68.0f;
  for (size_t i = 0; i < sizeof(credits) / sizeof(credits[0]); ++i) {
    DrawTextEx(game->font,
               credits[i].part,
               (Vector2){64.0f, y},
               line_size,
               1.0f,
               GOLD);
    DrawTextEx(game->font,
               credits[i].maker,
               (Vector2){320.0f, y},
               line_size,
               1.0f,
               WHITE);
    y += 72.0f;
  }
}

static void present_target(const Game *game) {
  float scale_x = (float)GetScreenWidth() / INTERNAL_WIDTH;
  float scale_y = (float)GetScreenHeight() / INTERNAL_HEIGHT;
  float scale = fmaxf(scale_x, scale_y);
  float draw_w = INTERNAL_WIDTH * scale;
  float draw_h = INTERNAL_HEIGHT * scale;
  Rectangle src = {0,
                   0,
                   (float)game->target.texture.width,
                   -(float)game->target.texture.height};
  Rectangle dst = {((float)GetScreenWidth() - draw_w) / 2.0f,
                   ((float)GetScreenHeight() - draw_h) / 2.0f,
                   draw_w,
                   draw_h};
  DrawTexturePro(
    game->target.texture, src, dst, (Vector2){0, 0}, 0, WHITE);
}

void draw_game(Game *game) {
  BeginTextureMode(game->target);
  // background
  ClearBackground(BACKGROUND_COLOR);
  if (IsTextureValid(game->background_texture)) {
    DrawTexture(game->background_texture, 0, 0, WHITE);
  }
  // Tiles
  BeginMode2D(game->camera);
  draw_all_tiles(game->map, game->sprite_sheet);
  bool has_plants = false;
  size_t tile_count =
    game->map->width * game->map->height * game->map->layer_count;
  for (size_t i = 0; i < tile_count; ++i) {
    if (game->map->tiles[i].layer == LR_PLANTS) {
      has_plants = true;
      break;
    }
  }
  if (has_plants) {
    BeginShaderMode(game->grass_shader.shader);
    for (size_t i = 0; i < tile_count; ++i) {
      Tile *tile = &game->map->tiles[i];
      if (tile->layer == LR_PLANTS) {
        DrawTexturePro(game->sprite_sheet,
                       tile->src,
                       tile->dest,
                       (Vector2){0, 0},
                       0.0f,
                       WHITE);
      }
    }
    EndShaderMode();
  }
  if (game->ending_phase == ENDING_SINK) {
    const float duration = 2.5f;
    float progress = game->ending_timer / duration;
    Color tint = WHITE;
    tint.a = (unsigned char)(255.0f * (1.0f - progress));
    DrawTexturePro(game->p.down_texture,
                   (Rectangle){0, 0, 16, 16},
                   game->p.dest_rec,
                   (Vector2){0, 0},
                   0.0f,
                   tint);
  } else if (game->ending_phase == ENDING_NONE) {
    draw_player(game->p);
  }

  if (game->ending_phase == ENDING_TREE
      || game->ending_phase == ENDING_CREDITS
      || game->ending_phase == ENDING_FINISHED) {
    float progress = 1.0f;
    if (game->ending_phase == ENDING_TREE) {
      progress = game->ending_timer / 2.0f;
      if (progress > 1.0f)
        progress = 1.0f;
      progress = 1.0f - powf(1.0f - progress, 3.0f);
    }
    float visible_height =
      (float)game->ending_tree_texture.height * progress;
    Rectangle source = {
      0.0f,
      (float)game->ending_tree_texture.height - visible_height,
      (float)game->ending_tree_texture.width,
      visible_height,
    };
    Rectangle tree = {
      game->ending_position.x
        - (float)game->ending_tree_texture.width / 2.0f,
      game->ending_position.y - visible_height,
      (float)game->ending_tree_texture.width,
      visible_height,
    };
    DrawTexturePro(game->ending_tree_texture,
                   source,
                   tree,
                   (Vector2){0, 0},
                   0.0f,
                   WHITE);
    if (game->ending_phase == ENDING_FINISHED) {
      const float eye_width = 3.0f;
      const float eye_height = 9.0f;
      const Color eye_green = (Color){160, 205, 132, 255};
      float eye_y = game->ending_position.y
                    - game->ending_tree_texture.height * 0.68f;
      for (int eye = -1; eye <= 1; eye += 2) {
        float eye_x =
          game->ending_position.x
          + (float)eye * game->ending_tree_texture.width * 0.12f;
        DrawRectangleRec(
          (Rectangle){eye_x - eye_width / 2.0f
                        + game->ending_eye_offset.x,
                      eye_y - eye_height / 2.0f
                        + game->ending_eye_offset.y,
                      eye_width,
                      eye_height},
          eye_green);
      }
    }
  }
  if (game->active_sign_text[0] != '\0') {
    draw_sign_text_box(
      game->active_sign_text, &game->p, 4, 16, game->font);
  }
  EndMode2D();

  if (game->ending_phase == ENDING_CREDITS)
    draw_ending_credits(game);

  // HUD, it is drawn on top of the world
  if (game->ending_phase == ENDING_NONE && game->settings.hud_on) {
    draw_coin_hud(&game->p, game->sprite_sheet, game->font);
    draw_dash_hud(&game->p);
  }
  if (game->ending_phase == ENDING_NONE
      && game->double_jump_notification_timer > 0.0f) {
    const char *notification = "double jump unlocked!";
    const float font_size = 64.0f;
    Vector2 text_size =
      MeasureTextEx(game->font, notification, font_size, 1.0f);
    Vector2 text_position = {
      ((float)INTERNAL_WIDTH - text_size.x) / 2.0f,
      64.0f};
    DrawTextEx(game->font,
               notification,
               (Vector2){text_position.x + 3.0f, text_position.y + 3.0f},
               font_size,
               1.0f,
               BLACK);
    DrawTextEx(game->font,
               notification,
               text_position,
               font_size,
               1.0f,
               GOLD);
  }

  DrawRectangleRec(
    (Rectangle){0, 0, (float)INTERNAL_WIDTH, (float)INTERNAL_HEIGHT},
    (Color){0, 0, 0, (u8)game->alpha});

  EndTextureMode();

  BeginDrawing();
  ClearBackground(BLACK);
  present_target(game);

  if (game->ending_phase == ENDING_NONE && game->in_settings) {
    draw_pause_overlay(
      &game->settings_menu, game->font, game->is_paused, "SETTINGS");
  } else if (game->ending_phase == ENDING_NONE) {
    draw_pause_overlay(
      &game->pause_menu, game->font, game->is_paused, "PAUSED");
  }

  EndDrawing();
}
