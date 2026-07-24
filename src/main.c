// TODO: Add a game state
// TODO: Add a main menu
#include "state.h"
#include <raylib.h>
int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(1067, 600, "const char *title");
  MaximizeWindow();

  while (!WindowShouldClose()) {
    run_state(ST_GAMEPLAY);

    CloseWindow();
    return 0;
  }
}
