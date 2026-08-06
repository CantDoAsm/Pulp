#ifndef OVER_H
#define OVER_H
#include "state.h"

void loss_fade_out(float *alpha, float dt, Gameplay_State *gs);
void loss_state(Gameplay_State *gs, Menu loss_menu, Level current_level);
void loss_fade_in(float *alpha, float dt, Gameplay_State *gs);

#endif
