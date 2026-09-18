#include "over.h"
#include "state.h"
#define FADE_SPEED 300.0f
void loss_fade_out(float *alpha, float dt, state_t *state) {
  while (*alpha >= 255) {
    *alpha += FADE_SPEED * dt;
  }
  *state = ST_LOSS;
}
void loss_fade_in(float *alpha, float dt, state_t *state) {
  while (*alpha <= 255) {
    *alpha -= FADE_SPEED * dt;
  }
  *state = ST_GAMEPLAY;
}
