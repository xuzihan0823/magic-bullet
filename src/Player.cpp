#include "Player.h"
#include "raylib.h"
const float PLAYER_FRAME_TIME{0.3F}; // 规定每0.3秒才换动作
Player::Player() {
  Image sprite_sheet = LoadImage("assets/character_and_spell.png");
  texture = LoadTextureFromImage(sprite_sheet); // 载入显存
  UnloadImage(sprite_sheet);
}
Player::~Player() {
  UnloadTexture(texture); // 析构函数，当player对象销毁将显存的贴图毁掉
}
void Player::draw() const {
  DrawTextureRec(texture, curr_frame_rec, position, WHITE);
}
void Player::update() {
  timer += GetFrameTime();
  update_frame();
  if (IsKeyDown(KEY_LEFT)) {
    position.x -= 200.0f * GetFrameTime();
  }
  if (IsKeyDown(KEY_RIGHT)) {
    position.x += 200.0f * GetFrameTime();
  }
  if (IsKeyDown(KEY_UP)) {
    position.y -= 200.0f * GetFrameTime();
  }
  if (IsKeyDown(KEY_DOWN)) {
    position.y += 200.0f * GetFrameTime();
  }
}

void Player::update_frame() {
  if (timer >= PLAYER_FRAME_TIME) {
    frame = (frame + 1) % 4;
    curr_frame_rec.x = PLAYER_FRAME_START_X + frame * PLAYER_FRAME_WIDTH;
    timer = 0.0f;
  }
} // 动效的逻辑
