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
  if (game->map->layer_count >= LR_PLANTS) {
    BeginShaderMode(game->grass_shader.shader);

    size_t tiles_per_layer = game->map->width * game->map->height;
    Tile *layer_tiles =
      &game->map->tiles[(LR_PLANTS - 1) * tiles_per_layer];
    for (size_t i = 0; i < tiles_per_layer; ++i) {
      Tile *t = &layer_tiles[i];
      DrawTexturePro(game->sprite_sheet,
                     t->src,
                     t->dest,
                     (Vector2){0, 0},
                     0.0f,
                     WHITE);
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
