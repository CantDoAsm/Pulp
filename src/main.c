// TODO: Add a game state
// TODO: Add a main menu
#include "state.h"
#include <raylib.h>
int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(1067, 600, "const char *title");
  MaximizeWindow();
  SetTargetFPS(60);

  while (!WindowShouldClose()) {
    if (IsKeyDown(KEY_F10)) {
      ToggleBorderlessWindowed();
    }
    run_state(ST_GAMEPLAY);
  }
  CloseWindow();
  return 0;
}
