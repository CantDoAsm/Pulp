#ifndef OVER_H
#define OVER_H
#include "state.h"

void loss_fade_out(float *alpha, float dt, gameplay_state_t *gs);
void loss_fade_in(float *alpha, float dt, gameplay_state_t *gs);

#endif
