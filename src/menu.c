#include "menu.h"
#include "player.h"
#include "save.h"
#include "state.h"
#include <raylib.h>
#include <stddef.h>
#include <stdlib.h>
Menu save_menu = {
    .font_size = 32,
    .index = 0,
    .item_count = 4,
    .items = {
        (MenuItem){.text = "SLOT ONE", .color = WHITE, .type = MI_SLOT_ONE},
        (MenuItem){.text = "SLOT TWO", .color = WHITE, .type = MI_SLOT_TWO},
        (MenuItem){.text = "SLOT THREE", .color = WHITE, .type = MI_SLOT_THREE},
        (MenuItem){.text = "EXIT", .color = WHITE, .type = MI_EXIT}}};
void update_menu(Menu *m, MenuItemArg *arg, Save *s, Player *p,
                 Vector2 starting_pos) {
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
      *arg->state = ST_GAMEPLAY;

      break;
    default:
      puts("don't know what to do");
      break;
    }
  }
}
void draw_menu(Menu m, const char *title) {
  Color color = BLACK;
  int title_font_size = 80;
  ClearBackground(BLACK);

  int title_width = MeasureText(title, title_font_size);
  DrawText(title, (GetScreenWidth() / 2) - (title_width / 2),
           (GetScreenHeight() / 6) - title_font_size, title_font_size,
           RAYWHITE);

  for (int i = 0; i < m.item_count; ++i) {
    if (m.index == i) {
      color = BLUE;
    } else {
      color = DARKBLUE;
    }
    int item_width = MeasureText(m.items[i].text, m.font_size);
    int item_x = (GetScreenWidth() / 2) - (item_width / 2);
    int item_y = (GetScreenHeight() / 2) + (i * m.font_size);
    DrawText(m.items[i].text, item_x, item_y, m.font_size, color);
  }
}

void exit_action(state_t *st) {
  (void)st; // silence compiler
}
void continue_action(bool *is_paused) {
  if (is_paused) {
    *is_paused = false;
  }
}
void main_menu_state(state_t *current_state, Menu *main_menu, Save *s,
                    bool *should_close) {
  Menu *active_menu = main_menu;
  MenuItemArg arg = {.state = current_state, .is_paused = 0,
                     .should_close = should_close};

  if (s->slot == 0) {
    active_menu = &save_menu;
  }

  update_menu(active_menu, &arg, s, NULL, (Vector2){0, 0});
  BeginDrawing();
  draw_menu(*active_menu, s->slot == 0 ? "SELECT SAVE" : "GAME");
  EndDrawing();
}
