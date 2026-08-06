#include <raylib.h>

int main(void) {

  InitWindow(1067, 600, "const char *title");
  InitAudioDevice();
  Sound s = LoadSound("jump.wav");
  while (!WindowShouldClose()) {
    if (IsKeyPressed(KEY_SPACE)) {
      PlaySound(s);
    }
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText("PRESS SPACE fOR SOUND", 0, 0, 64, GREEN);
    EndDrawing();
  }
  return 0;
}
