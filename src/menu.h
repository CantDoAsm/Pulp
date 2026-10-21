#ifndef MENU_H
#define MENU_H
#define MAX_MENU_ITEMS 16
#include "player.h"
#include "save.h"
#include "state.h"
#include <raylib.h>
#include <stdbool.h>

// forward declaring game struct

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
  Gameplay_State *gs;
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
                 Vector2 starting_pos, Sound select_sound);
void draw_menu(Menu m, Font font, Texture2D background, const char *title);
#endif
