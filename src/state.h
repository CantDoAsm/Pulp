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
  ST_GAMEPLAY,
  //
} state_t;
typedef enum {
  GS_NORMAL,
  GS_FADE_IN,
  GS_LOAD_LEVEL,
  GS_FADE_OUT,
  GS_OVER_FADE_OUT,
  GS_OVER_FADE_IN,
  GS_LOSS
} gameplay_state_t;
void run_game(void);
#endif
