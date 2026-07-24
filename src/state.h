#ifndef STATE_H
#define STATE_H
typedef enum { ST_MAIN_MENU, ST_GAMEPLAY } state_t;

void run_state(state_t state);
#endif
