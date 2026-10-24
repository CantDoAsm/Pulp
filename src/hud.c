#include "hud.h"
#include "state.h"

#include <math.h>
#include <string.h>

#define TEXTBOX_FONT_SIZE 32

static int count_text_lines(const char *message) {
  int line_count = 0;
  const char *start = message;
  const char *end = NULL;

  while (start && *start) {
    end = strchr(start, '\n');
    line_count++;
    if (!end)
      break;
    start = end + 1;
  }

  return line_count;
}

static float measure_text_box_width(const char *message,
                                    int font_size,
                                    Font font) {
  float max_width = 0.0f;
  const char *start = message;
  const char *end = NULL;

  while (start && *start) {
    end = strchr(start, '\n');
    size_t length = end ? (size_t)(end - start) : strlen(start);
    if (length > 0) {
      char buffer[256];
      if (length >= sizeof(buffer))
        length = sizeof(buffer) - 1;
      memcpy(buffer, start, length);
      buffer[length] = '\0';
      Vector2 size =
        MeasureTextEx(font, buffer, (float)font_size, 1.0f);
      if (size.x > max_width)
        max_width = size.x;
    }
    if (!end)
      break;
    start = end + 1;
  }

  return max_width;
}

static void draw_text_box_lines(const char *message,
                                Vector2 box_position,
                                int font_size,
                                int line_count,
                                float line_height,
                                Font font) {
  const char *start = message;
  for (int i = 0; i < line_count; i++) {
    const char *end = strchr(start, '\n');
    size_t length = end ? (size_t)(end - start) : strlen(start);
    char buffer[256];
    if (length >= sizeof(buffer))
      length = sizeof(buffer) - 1;
    memcpy(buffer, start, length);
    buffer[length] = '\0';
    Vector2 line_pos = {box_position.x,
                        box_position.y + (float)i * line_height};
    DrawTextEx(font, buffer, line_pos, (float)font_size, 1.0f, BLACK);
    if (!end)
      break;
    start = end + 1;
  }
}

void draw_coin_hud(const Player *player,
                   const Texture2D sprite_sheet,
                   const Font font) {
  Rectangle coin_ui = {4, 4, 256, 128};
  DrawRectangleRounded(coin_ui, 0.25f, 4, Fade(BLACK, 0.4f));
  Rectangle coin_icon_src = {192, 0, 16, 16};
  Rectangle coin_icon_dst = {8, 6, 128, 128};
  DrawTexturePro(sprite_sheet,
                 coin_icon_src,
                 coin_icon_dst,
                 (Vector2){0, 0},
                 0,
                 WHITE);
  DrawTextEx(font,
             TextFormat("%d", player->coins),
             (Vector2){160, 40},
             64,
             1.0f,
             GOLD);
}

void draw_dash_hud(const Player *player) {
  const Rectangle dash_ui = {4, 136, 256, 36};
  const Rectangle meter = {12, 144, 240, 20};
  const float recharge = fmaxf(
    0.0f,
    fminf(1.0f, 1.0f - player->cooldown / PLAYER_DASH_COOLDOWN));
  const Color status_color = player->is_dashing         ? SKYBLUE
                             : player->cooldown <= 0.0f ? LIME
                                                        : GOLD;

  DrawRectangleRounded(dash_ui, 0.25f, 4, Fade(BLACK, 0.4f));
  DrawRectangleRounded(meter, 0.5f, 4, DARKGRAY);
  if (recharge > 0.0f) {
    Rectangle fill = meter;
    fill.width *= recharge;
    DrawRectangleRounded(fill, 0.5f, 4, status_color);
  }
}

void draw_sign_text_box(const char *message,
                        const Player *player,
                        int padding,
                        int font_size,
                        Font font) {
  const int line_count = count_text_lines(message);
  const float max_width =
    measure_text_box_width(message, font_size, font);
  const float line_height = (float)font_size + 2.0f;
  Vector2 box_position = {(float)player->dest_rec.x + 8.0f,
                          (float)player->dest_rec.y - 28.0f};
  box_position.x = floorf(box_position.x);
  box_position.y = floorf(box_position.y);
  Rectangle box_rec = {(float)box_position.x - (float)padding,
                       (float)box_position.y - (float)padding,
                       max_width + (float)(padding * 2),
                       (float)line_count * line_height
                         + (float)(padding * 2)};

  DrawRectangleRec(box_rec, WHITE);
  DrawRectangleLinesEx(box_rec, 2, BLACK);

  draw_text_box_lines(
    message, box_position, font_size, line_count, line_height, font);
}

void draw_pause_overlay(const Menu *menu,
                        Font font,
                        bool is_paused,
                        const char *title) {
  if (!is_paused)
    return;
  Color color = BLACK;
  int title_font_size = 180;
  // the game stays visible behind the menu
  DrawRectangle(
    0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.75f));
  Vector2 title_width =
    MeasureTextEx(font, title, title_font_size, 1);
  DrawTextEx(
    font,
    title,
    (Vector2){((float)GetScreenWidth() / 2) - (title_width.x) / 2, 0},
    title_font_size,
    6,
    WHITE);
  for (int i = 0; i < menu->item_count; ++i) {
    if (menu->index == i) {
      color = BLUE;
    } else {
      color = DARKBLUE;
    }
    Vector2 item_width = MeasureTextEx(
      font, menu->items[i].text, (float)menu->font_size, 1);
    float item_x =
      ((float)GetScreenWidth() / 2.0f) - (item_width.x / 2.0f);
    float item_y = ((float)GetScreenHeight() / 2.0f)
                   + ((float)i * (float)menu->font_size);
    DrawTextEx(font,
               menu->items[i].text,
               (Vector2){item_x, item_y},
               (float)menu->font_size,
               1,
               color);
  }
}
