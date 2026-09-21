#include "raylib.h"

int main(void) {
  InitWindow(800, 450, "test");

  while (!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    DrawText("Hello", 20, 20, 20, BLACK);
    EndDrawing();
  }

  CloseWindow();
}
