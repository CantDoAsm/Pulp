#ifndef LEVEL_H
#define LEVEL_H
#define LEVEL_COUNT 4
#include "save.h"
#include "state.h"

#include <raylib.h>
#include <stddef.h>
typedef struct Level {
  Vector2 starting_pos;
  const char *path;
  Music track;
} Level;

void fade_out(float *alpha, float dt, gameplay_state_t *gs);
bool next_level(int *current_level,
                Map **current_map,
                Level *levels,
                gameplay_state_t *gs,
                Player *p,
                Save *s);
void fade_in(float *alpha, float dt, gameplay_state_t *gs);
#endif
