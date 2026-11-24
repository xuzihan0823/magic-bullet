#ifndef TOUHOU_ENEMY_H
#define TOUHOU_ENEMY_H

#include "raylib.h"
#include "spell_manager.h"
#include <functional>

const float ENEMY_FRAME_WIDTH{64.0F};  // ENEMY图片宽度
const float ENEMY_FRAME_HEIGHT{64.0F}; // ENEMY图片高度

struct Enemy {
  Texture2D texture;
  int frame{0};
  Rectangle curr_frame_rec{0.0F, 0.0F, ENEMY_FRAME_WIDTH, ENEMY_FRAME_HEIGHT};

  Vector2 position{
      static_cast<float>(GetScreenWidth() / 2 - ENEMY_FRAME_WIDTH / 2),
      ENEMY_FRAME_HEIGHT};
  float frame_timer{0.0F};
  float behavior_timer{0.0F}; // enemy行为计时器
  SpellManager &spell_manager;
  std::function<void()> behavior_update_func;

  Enemy(SpellManager &);
  ~Enemy();

  void draw() const;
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
