#ifndef STATE_H
#define STATE_H
#include "player.h"
#include "tile.h"
#include <raylib.h>
#include <stdbool.h>
typedef struct Level Level;
typedef struct Menu Menu;
typedef enum {
  ST_MAIN_MENU,
  ST_GAMEPLAY
  //
} state_t;
typedef enum {
  GS_NORMAL,
  GS_FADE_IN,
  GS_LOAD_LEVEL,
  GS_FADE_OUT,
} Gameplay_State;
typedef struct {
  Player p;
  bool is_paused;
  Map *map;
  int current_level;
  Level *levels;
  Gameplay_State gs;
  state_t state;
  Menu *main_menu;
  Menu *pause_menu;
  Camera2D camera;
  Texture2D sprite_sheet;
} Game;
void run_game(void);
#endif
