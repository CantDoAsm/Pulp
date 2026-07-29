#ifndef LEVEL_H
#define LEVEL_H
#include "player.h"
#include "state.h"
#include "tile.h"
#include <raylib.h>

typedef struct {
  Vector2 starting_pos;
  const char *path;
} Level;
void fade_out(float *alpha, float dt, Gameplay_State *gs);
void next_level(int *current_level, Map **current_map, Level *levels,
                Gameplay_State *gs, Player *p);
void fade_in(float *alpha, float dt, Gameplay_State *gs);
#endif
