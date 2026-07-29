#ifndef STATE_H
#define STATE_H
typedef enum { ST_MAIN_MENU, ST_GAMEPLAY } state_t;
typedef enum {
  GS_NORMAL,
  GS_FADE_IN,
  GS_LOAD_LEVEL,
  GS_FADE_OUT,
} Gameplay_State;

void run_game(void);
#endif
