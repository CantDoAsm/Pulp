#include "menu.h"
#include "state.h"
#include <raylib.h>
#include <stddef.h>
#include <stdlib.h>
void update_menu(Menu *m, state_t *current_state) {
  int gamepad_next = (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) >= 0.5f ||
                      IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN));
  int gamepad_enter = IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
  if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN) || gamepad_next) {
    m->index = (m->index + 1) % m->item_count;
  }
  if (IsKeyPressed(KEY_ENTER) || gamepad_enter) {
    m->items[m->index].action(current_state);
  }
}
void draw_menu(Menu m, const char *title) {
  Color color = BLACK;
  int screen_centre_x = GetScreenWidth() / 2 - m.font_size;
  int screen_centre_y = GetScreenHeight() / 2 - m.font_size;
  ClearBackground(BLACK);
  DrawText(title, (GetScreenWidth() / 2) - m.font_size - m.font_size / 2,
           (GetScreenHeight() / 6) - m.font_size, 80, RAYWHITE);
  for (int i = 0; i < m.item_count; ++i) {
    if (m.index == i) {
      color = BLUE;
    } else if (m.index != i) {
      color = DARKBLUE;
    }
    DrawText(m.items[i].text, screen_centre_x,
             screen_centre_y + (i * m.font_size), m.font_size, color);
  }
}
void update_pause_menu(Menu *m, bool *is_paused) {

  int gamepad_next = (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) >= 0.5f ||
                      IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN));
  int gamepad_enter = IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
  if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN) || gamepad_next) {
    m->index = (m->index + 1) % m->item_count;
  }
  if (IsKeyPressed(KEY_ENTER) || gamepad_enter) {
    if (m->index == 0)
      *is_paused = false;
    else if (m->index == 1)
      exit(0);
  }
}
void start_action(state_t *current_state) { *current_state = ST_GAMEPLAY; }
void exit_action(state_t *st) {
  (void)st; // silence compiler
  exit(0);
}
void continue_action(bool *is_paused) { *is_paused = false; }
void main_menu_state(state_t *current_state, Menu *main_menu) {
  update_menu(main_menu, current_state);
  BeginDrawing();
  draw_menu(*main_menu, "GAME");
  EndDrawing();
}
