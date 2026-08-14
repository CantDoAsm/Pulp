#ifndef LEVEL_H
#define LEVEL_H
#define MAX_SIGNS 8
#define LEVEL_COUNT 4
#include "save.h"
#include "sign.h"
#include "state.h"
#include <raylib.h>
#include <stddef.h>
typedef struct Level {
  Vector2 starting_pos;
  const char *path;
  Sign signs[MAX_SIGNS];
} Level;

void fade_out(float *alpha, float dt, Gameplay_State *gs);
void next_level(int *current_level, Map **current_map, Level *levels,
                Gameplay_State *gs, Player *p, Save *s);
void fade_in(float *alpha, float dt, Gameplay_State *gs);
#endif
