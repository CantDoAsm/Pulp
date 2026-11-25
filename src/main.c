#include "state.h"
#define MAX_FPS 60
#define INIT_RES 1280, 720
#include <raylib.h>
int main(void) {
  if (!FileExists("assets")) {
    if (FileExists("../assets")) {
      ChangeDirectory("..");
    }
  }

  SetTraceLogLevel(LOG_WARNING);
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(INIT_RES, "pulp");
  InitAudioDevice();
  SetWindowState(FLAG_WINDOW_MAXIMIZED);
  SetTargetFPS(MAX_FPS);
  SetExitKey(KEY_NULL);

  run_game();
  CloseAudioDevice();
  CloseWindow();

  return 0;
}
