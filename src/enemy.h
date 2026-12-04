#ifndef TOUHOU_ENEMY_H
#define TOUHOU_ENEMY_H

#include "raylib.h"
#include "spell_manager.h"
#include <functional>

const float ENEMY_FRAME_WIDTH{70.0F};  // ENEMY图片宽度
const float ENEMY_FRAME_HEIGHT{70.0F}; // ENEMY图片高度
const float ENEMY_FRAME_START_X{10.0F};
const float ENEMY_FRAME_START_Y{35.0F};
const float ENEMY_FRAME_STRIDE{80.0F};

static constexpr float ENEMY_HIT_RADIUS = 15.0f;
struct Enemy {
  Texture2D texture;
  int frame{0}; // 当前帧数
  Rectangle curr_frame_rec{ENEMY_FRAME_START_X, ENEMY_FRAME_START_Y,
                           ENEMY_FRAME_WIDTH, ENEMY_FRAME_HEIGHT};

  Vector2 position{
      static_cast<float>(GetScreenWidth() / 2 - ENEMY_FRAME_WIDTH / 2),
      ENEMY_FRAME_HEIGHT};
  float frame_timer{0.0F};
  float behavior_timer{0.0F}; // enemy行为计时器
  SpellManager &spell_manager;
  std::function<void()> behavior_update_func;

  int hp{100};
  int max_hp = {100};
  void take_damage(int dmg);
  bool is_alive() const { return hp > 0; }

  Enemy(SpellManager &);
  ~Enemy();

  void draw() const;
  void draw_hp() const;
  void update();
  void update_frame();

  auto get_center_position() const -> Vector2;

  void cool_down();

  float spell1_radian_degree{0.0F};
  void cast_spell1(); // 释放魔法弹

  int spell2_count{0};
  void cast_spell2();
};

#endif
