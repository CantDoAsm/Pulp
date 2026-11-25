#include "hud.h"
#include "player.h"
#include "render.h"
#include "res.h"
#include "tile.h"

#include <math.h>
#include <stdint.h>
typedef uint8_t u8;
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
  // Player
  draw_player(game->p);
  if (game->active_sign_text[0] != '\0') {
    draw_sign_text_box(
      game->active_sign_text, &game->p, 4, 16, game->font);
  }
  EndMode2D();

  // HUD, it is drawn on top of the world
  if (game->settings.hud_on) {
    draw_coin_hud(&game->p, game->sprite_sheet, game->font);
    draw_dash_hud(&game->p);
  }
  if (game->double_jump_notification_timer > 0.0f) {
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

  if (game->in_settings) {
    draw_pause_overlay(
      &game->settings_menu, game->font, game->is_paused, "SETTINGS");
  } else {
    draw_pause_overlay(
      &game->pause_menu, game->font, game->is_paused, "PAUSED");
  }

  EndDrawing();
}
