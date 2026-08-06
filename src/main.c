#include "state.h"
#include <raylib.h>
int main(void) {
  if (!FileExists("assets")) {
    if (FileExists("../assets")) {
      ChangeDirectory("..");
    }
  }

  SetTraceLogLevel(LOG_WARNING);
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(1067, 600, "const char *title");
  InitAudioDevice();
  SetWindowState(FLAG_WINDOW_MAXIMIZED);
  SetTargetFPS(60);
  SetExitKey(KEY_NULL);

  run_game();
  CloseAudioDevice();
  CloseWindow();

  return 0;
}
