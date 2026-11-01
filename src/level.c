#include "level.h"
#include "save.h"

#include <raylib.h>
#include <stdio.h>
#define FADE_SPEED 300.0f
void fade_out(float *alpha, float dt, gameplay_state_t *gs) {
  *alpha += FADE_SPEED * dt;
  if (*alpha >= 255) {
    *alpha = 255;
    *gs = GS_LOAD_LEVEL;
  }
}
bool next_level(int *current_level,
                Map **current_map,
                Level *levels,
                gameplay_state_t *gs,
                Player *p,
                Save *s) {
  if (*current_level >= (LEVEL_COUNT - 1)) {
    *gs = GS_NORMAL;
    return true;
  }

  int next_level_index = *current_level + 1;
  Map *next_map = load_map_from_file(levels[next_level_index].path);
  if (!next_map) {
    fprintf(stderr,
            "Could not load level %d\n",
            next_level_index);
    return false;
  }

  free_map(*current_map);
  *current_map = next_map;
  *current_level = next_level_index;
  s->current_level = next_level_index;
  p->dest_rec.x = levels[next_level_index].starting_pos.x;
  p->dest_rec.y = levels[next_level_index].starting_pos.y;
  save_progress(*s);
  *gs = GS_FADE_IN;
  return true;
}
void fade_in(float *alpha, float dt, gameplay_state_t *gs) {
  *alpha -= FADE_SPEED * dt;
  if (*alpha <= 0.0f) {
    *alpha = 0;
    *gs = GS_NORMAL;
  }
}
