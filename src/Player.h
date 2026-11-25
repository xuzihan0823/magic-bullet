#pragma once
#include "raylib.h"
static constexpr float PLAYER_FRAME_START_X = 16.0F;
class Player {
public:
  Texture2D texture; // 玩家贴图
  Player();
  ~Player();
  void draw() const;
  void update();

  void update(float deltaTime, int screenWidth, int screenHeight);

private:
  void update_frame();
  static constexpr float PLAYER_FRAME_WIDTH = 32.0f;
  static constexpr float PLAYER_FRAME_HEIGHT = 48.0f;

  Rectangle curr_frame_rec{PLAYER_FRAME_START_X, 16.0F, PLAYER_FRAME_WIDTH,
                           PLAYER_FRAME_HEIGHT};
  Vector2 position{464.0f, 600.0f}; // 默认放在底部中间
  float timer = 0.0f;

  int frame = 0;
};