// TODO: Add a game state
// TODO: Add a main menu
#include "state.h"
#include <raylib.h>
int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(1067, 600, "const char *title");
  MaximizeWindow();
  SetTargetFPS(60);

  run_game();
  CloseWindow();
  return 0;
}
