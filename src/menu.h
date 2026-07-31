#ifndef MENU_H
#define MENU_H
#define MAX_MENU_ITEMS 16
#include "state.h"
#include <raylib.h>
#include <stdbool.h>
typedef struct {
  const char *text;
  Color color;
  void (*action)(state_t *current_state);
} MenuItem;
typedef struct Menu {
  int index;
  int item_count;
  int font_size;
  MenuItem items[MAX_MENU_ITEMS];
} Menu;
void update_menu(Menu *m, state_t *current_state);
void draw_menu(Menu m, const char *title);
void update_pause_menu(Menu *m, bool *is_paused);
void main_menu_state(state_t *current_state, Menu *main_menu);
void start_action(state_t *current_state);
void exit_action(state_t *current_state);
void continue_action(bool *is_paused);
#endif
