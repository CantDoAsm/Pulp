#include "menu.h"
#include "player.h"
#include "res.h"
#include "save.h"
#include "state.h"
#include <raylib.h>
#include <stddef.h>
#include <stdlib.h>
#define TITLE_SIZE 180
#define ITEM_SIZE 80
#define TARGET_RES_RECT                                                        \
  (Rectangle) { 0, 0, INTERNAL_WIDTH, INTERNAL_HEIGHT }
#define CUR_RES_RECT                                                           \
  (Rectangle) { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() }
void update_menu(Menu *m, MenuItemArg *arg, Save *s, Player *p,
                 Vector2 starting_pos, Sound select_sound) {
  int gamepad_next = (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) >= 0.5f ||
                      IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN));
  int gamepad_enter = IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
  int gamepad_prev = (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) <= -0.5f ||
                      IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_UP));
  if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN) || gamepad_next) {
    m->index = (m->index + 1) % m->item_count;
  }
  if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP) || gamepad_prev) {
    m->index = (m->index - 1 + m->item_count) % m->item_count;
  }

  if (IsKeyPressed(KEY_ENTER) || gamepad_enter) {
    PlaySound(select_sound);
    switch (m->items[m->index].type) {
    case MI_START:
      if (arg && arg->state) {
        *arg->state = ST_GAMEPLAY;
      }
      break;
    case MI_EXIT:
      if (arg && arg->should_close) {
        *arg->should_close = true;
      }
      break;
    case MI_CONTINUE:
      if (arg && arg->is_paused) {
        *arg->is_paused = !*arg->is_paused;
      }
      break;
    case MI_SLOT_ONE:
      load_save_from_file(s, "saves/slot_one.sav");
      s->slot = 1;
      break;
    case MI_SLOT_TWO:
      load_save_from_file(s, "saves/slot_two.sav");
      s->slot = 2;
      break;
    case MI_SLOT_THREE:
      load_save_from_file(s, "saves/slot_three.sav");
      s->slot = 3;
      break;
    case MI_RESTART:
      if (!p) {
        fprintf(stderr, "Player not provided to restart function!");
        exit(1);
      }
      p->dest_rec.x = starting_pos.x;
      p->dest_rec.y = starting_pos.y;
      if (arg && arg->gs) {
        *arg->gs = GS_OVER_FADE_IN;
      } else if (arg && arg->state) {
        *arg->state = ST_GAMEPLAY;
      }
      break;
    default:
      puts("don't know what to do");
      break;
    }
  }
}
void draw_menu(Menu m, Font font, Texture2D background, const char *title) {
  Color color = BLACK;
  float title_font_size = TITLE_SIZE;
  ClearBackground(BLACK);
  DrawTexturePro(background, TARGET_RES_RECT, CUR_RES_RECT, (Vector2){0, 0}, 0,
                 WHITE);
  Vector2 title_width = MeasureTextEx(font, title, title_font_size, 1);
  DrawTextEx(font, title,
             (Vector2){((float)GetScreenWidth() / 2) - (title_width.x / 2),
                       ((float)GetScreenHeight() / 6) - (title_width.y / 2)},
             title_font_size, 1, WHITE);
  for (int i = 0; i < m.item_count; ++i) {
    if (m.index == i) {
      color = WHITE;
    } else {
      color = DARKGRAY;
    }
    Vector2 item_width =
        MeasureTextEx(font, m.items[i].text, (float)m.font_size, 1);
    float item_x = ((float)GetScreenWidth() / 2.0f) - (item_width.x / 2.0f);
    float item_y =
        ((float)GetScreenHeight() / 2.0f) + ((float)i * (float)m.font_size);
    DrawTextEx(font, m.items[i].text, (Vector2){(float)item_x, (float)item_y},
               (float)m.font_size, 1, color);
  }
}
