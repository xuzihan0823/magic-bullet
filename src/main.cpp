#include "raylib.h"
#include "Player.h"
int main()
{
    const int screenWidth = 960;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, " 魔法射击");
    SetTargetFPS(60);
    {
        Player player;
        while (!WindowShouldClose())
        {
            player.update();

            BeginDrawing();
            ClearBackground(WHITE);
            player.draw();
            EndDrawing();
        }
    }

    CloseWindow();
    return 0;
}