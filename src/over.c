#include "over.h"
#include "state.h"
#define FADE_SPEED 300.0f
void loss_fade_out(float *alpha, float dt, gameplay_state_t *gs) {
  *alpha += FADE_SPEED * dt;
  if (*alpha >= 255) {
    *alpha = 255;
    *gs = GS_LOSS;
  }
}
void loss_fade_in(float *alpha, float dt, gameplay_state_t *gs) {
  *alpha -= FADE_SPEED * dt;
  if (*alpha <= 0) {
    *alpha = 0;
    *gs = GS_NORMAL;
  }
}
