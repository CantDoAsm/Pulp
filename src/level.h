#ifndef LEVEL_H
#define LEVEL_H
#include "tile.h"
#include <raylib.h>
#include <stddef.h>

typedef struct {
  Vector2 starting_pos;
  const char *path;
} Level;

#endif
