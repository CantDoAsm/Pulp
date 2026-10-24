#ifndef MENU_H
#define MENU_H
#define MAX_MENU_ITEMS 16
#define MENU_ITEM_TEXT_MAX 32
#include "config.h"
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
  MI_SETTINGS,
  MI_BACK,
  MI_SFX,
  MI_MUSIC,
  MI_DEATH_MENU,
  MI_HUD,
} menu_item_t;

typedef struct {
  state_t *state;
  gameplay_state_t *gs;
  bool *is_paused;
  bool *should_close;
  // the settings that are changed by the settings menu
  Config *config;
  // opens or closes the settings menu
  bool *settings_open;
} MenuItemArg;

typedef struct {
  char text[MENU_ITEM_TEXT_MAX];
  Color color;
  menu_item_t type;
} MenuItem;
typedef struct Menu {
  int index;
  int item_count;
  int font_size;
  MenuItem items[MAX_MENU_ITEMS];
} Menu;
void update_menu(Menu *m,
                 MenuItemArg *arg,
                 Save *s,
                 Player *p,
                 Vector2 starting_pos,
                 Sound select_sound);
void draw_menu(Menu m,
               Font font,
               Texture2D background,
               const char *title);
void refresh_settings_menu(Menu *m, const Config *config);
// Puts the player back to the start of the level
void restart_player(Player *p,
                    Vector2 starting_pos,
                    MenuItemArg *arg);
#endif
