#include "state.h"
#include <raylib.h>
int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(1067, 600, "const char *title");
  SetWindowState(FLAG_WINDOW_MAXIMIZED);
  SetTargetFPS(60);

  run_game();
  CloseWindow();

  return 0;
}
