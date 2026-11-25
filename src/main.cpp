#include "Player.h"
#include "enemy.h"
#include "raylib.h"
#include "spell_manager.h"

int main() {
  // 1. 初始化窗口
  constexpr int screenWidth = 960;
  constexpr int screenHeight = 720;

  InitWindow(screenWidth, screenHeight, "Magic Shooting Game");
  SetTargetFPS(60);

  {
    // 2. 创建游戏对象
    Player player;
    SpellManager spellManager;
    Enemy enemy(spellManager);

    // 3. 游戏主循环
    while (!WindowShouldClose()) {
      // 更新游戏逻辑
      player.update();
      enemy.update();
      spellManager.update();

      // 绘制游戏画面
      BeginDrawing();

      ClearBackground(RAYWHITE);

      enemy.draw();
      spellManager.draw();
      player.draw();

      DrawFPS(10, 10);

      EndDrawing();
    }
  }

  // 4. 关闭窗口
  CloseWindow();

  return 0;
}
