#include "Player.h"
#include "raylib.h"
#include "raymath.h"
#include "spell_manager.h"
#include <cmath>
const float PLAYER_FRAME_TIME{0.3F}; // 规定每0.3秒才换动作
Player::Player(SpellManager &sm) : spell_manager{sm} {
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
void Player::update(Vector2 target_pos) {
  timer += GetFrameTime();
  shoot_timer += GetFrameTime();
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
  if (shoot_timer >= 0.15f) {
    const Rectangle bullet_rec{344.0F, 253.0F, 32.0F, 20.0F};
    const Vector2 spawn_pos{position.x + PLAYER_FRAME_WIDTH / 2.0F, position.y};

    // 算从子弹出身点指向敌人的单位方向向量
    const Vector2 dir =
        Vector2Normalize(Vector2Subtract(target_pos, spawn_pos));

    // 速度 = 方向 * 速率
    const Vector2 velocity = Vector2Scale(dir, 500.0F);

    // 原图弹头向右，用atan算出朝向目标的角度
    const float rotation = std::atan2(dir.y, dir.x) * RAD2DEG;

    auto update_func = [](Vector2 v) { return v; };
    spell_manager.add_spell(bullet_rec, spawn_pos, velocity, update_func,
                            rotation, true);
    shoot_timer = 0.0f;
  }
}

void Player::update_frame() {
  if (timer >= PLAYER_FRAME_TIME) {
    frame = (frame + 1) % 4;
    curr_frame_rec.x = PLAYER_FRAME_START_X + frame * PLAYER_FRAME_WIDTH;
    timer = 0.0f;
  }
} // 动效的逻辑
