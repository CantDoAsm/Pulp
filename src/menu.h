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
typedef struct {
  int index;
  int item_count;
  int font_size;
  MenuItem items[MAX_MENU_ITEMS];
} Menu;
void update_menu(Menu *m, state_t *current_state);
void draw_menu(Menu m, const char *title);

#endif
