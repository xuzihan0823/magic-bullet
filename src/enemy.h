#pragma once

#include "raylib.h"
#include "spell_manager.h"
#include <functional>

const float ENEMY_FRAME_WIDTH{70.0F};  // ENEMY图片宽度
const float ENEMY_FRAME_HEIGHT{70.0F}; // ENEMY图片高度
const float ENEMY_FRAME_START_X{10.0F};
const float ENEMY_FRAME_START_Y{35.0F};
const float ENEMY_FRAME_STRIDE{80.0F};

static constexpr float ENEMY_HIT_RADIUS = 15.0f;

class Enemy {
public:
  int frame{0}; // 当前帧数
  Rectangle curr_frame_rec{ENEMY_FRAME_START_X, ENEMY_FRAME_START_Y,
                           ENEMY_FRAME_WIDTH, ENEMY_FRAME_HEIGHT};

  Vector2 position{
      static_cast<float>(GetScreenWidth() / 2 - ENEMY_FRAME_WIDTH / 2),
      ENEMY_FRAME_HEIGHT};
  Vector2 spawn_position{position}; // 初始生成位置
  Vector2 velocity{0.0f, 0.0f};
  float move_speed{100.0f};
  float move_timer{0.0f};

  float frame_timer{0.0F};
  float behavior_timer{0.0F}; // enemy行为计时器
  SpellManager &spell_manager;
  std::function<void()> behavior_update_func;

  float hit_radius{ENEMY_HIT_RADIUS};
  bool is_boss{true};
  int hp{100};
  int max_hp = {100};

  Enemy(SpellManager &);
  Enemy(SpellManager &sm, Vector2 spawn_pos, int max_hp = 100,
        float move_speed = 100.0f, float hit_radius = ENEMY_HIT_RADIUS,
        bool is_boss = false);
  virtual ~Enemy() = default;

  void take_damage(int dmg);
  bool is_alive() const { return hp > 0; }
  auto get_center_position() const -> Vector2;
  float get_hit_radius() const { return hit_radius; }
  void clamp_to_screen(float margin_x = 0.0f, float max_y_ratio = 0.5f);
  virtual bool is_out_of_screen(float margin = 60.0f) const;

  virtual void draw(const Texture2D &texture) const;
  virtual void draw_hp() const;
  virtual void update(Vector2 player_pos = {0.0f, 0.0f});

protected:
  // 子类重写此方法以实现各自独立的移动逻辑（默认静止）
  virtual void update_move(Vector2 player_pos, float dt) {}
  void update_frame();

  void cool_down();

  float spell1_radian_degree{0.0F};
  void cast_spell1(); // 释放魔法弹

  int spell2_count{0};
  void cast_spell2();
};
