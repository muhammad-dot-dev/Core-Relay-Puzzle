#include "raylib.h"

int main() {
    InitWindow(960, 640, "Core Relay");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Core Relay", 32, 32, 28, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}