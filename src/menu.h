#ifndef MENU_H
#define MENU_H
#define MAX_MENU_ITEMS 16
#include "player.h"
#include "save.h"
#include "state.h"
#include <raylib.h>
#include <stdbool.h>
typedef enum {
  MI_START,
  MI_EXIT,
  MI_RESTART,
  MI_CONTINUE,
  MI_SLOT_ONE,
  MI_SLOT_TWO,
  MI_SLOT_THREE,
} menu_item_t;
typedef struct {
  state_t *state;
  bool *is_paused;
  bool *should_close;
} MenuItemArg;

typedef struct {
  const char *text;
  Color color;
  menu_item_t type;
} MenuItem;
typedef struct Menu {
  int index;
  int item_count;
  int font_size;
  MenuItem items[MAX_MENU_ITEMS];
} Menu;
void update_menu(Menu *m, MenuItemArg *arg, Save *s, Player *p,
                 Vector2 starting_pos);
void draw_menu(Menu m, const char *title);
void main_menu_state(state_t *current_state, Menu *main_menu, Save *s,
                    bool *should_close);
void start_action(state_t *current_state);
void exit_action(state_t *current_state);
void continue_action(bool *is_paused);
#endif
