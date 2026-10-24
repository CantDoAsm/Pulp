#include "level.h"
#include "save.h"

#include <raylib.h>
#define FADE_SPEED 300.0f
void fade_out(float *alpha, float dt, gameplay_state_t *gs) {
  *alpha += FADE_SPEED * dt;
  if (*alpha >= 255) {
    *alpha = 255;
    *gs = GS_LOAD_LEVEL;
  }
}
void next_level(int *current_level,
                Map **current_map,
                Level *levels,
                gameplay_state_t *gs,
                Player *p,
                Save *s) {
  if (*current_level >= (LEVEL_COUNT - 1)) {
    *gs = GS_NORMAL;
    return;
  }
  (*current_level)++;
  s->current_level = *current_level;
  free_map(*current_map);
  *current_map = load_map_from_file(levels[*current_level].path);
  p->dest_rec.x = levels[*current_level].starting_pos.x;
  p->dest_rec.y = levels[*current_level].starting_pos.y;
  save_progress(*s);
  *gs = GS_FADE_IN;
}
void fade_in(float *alpha, float dt, gameplay_state_t *gs) {
  *alpha -= FADE_SPEED * dt;
  if (*alpha <= 0.0f) {
    *alpha = 0;
    *gs = GS_NORMAL;
  }
}
