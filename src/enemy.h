#pragma once

#include "raylib.h"
#include "spell_manager.h"
#include <cstdint>

constexpr float ENEMY_FRAME_TIME{0.3F};
constexpr float ENEMY_DRAW_SCALE{0.55F};

const float ENEMY1_FRAME_WIDTH{80.0F};
const float ENEMY1_FRAME_HEIGHT{124.0F};
constexpr int ENEMY1_FRAME_COUNT = 8;

const float ENEMY2_FRAME_WIDTH{90.0F};
const float ENEMY2_FRAME_HEIGHT{122.0F};
constexpr int ENEMY2_IDLE_FRAMES = 7;
constexpr int ENEMY2_DASH_FRAMES = 5;

static constexpr float ENEMY_HIT_RADIUS = 15.0f;

class Enemy {
public:
  int frame{0};               // 当前帧数
  Rectangle curr_frame_rec{}; // 敌人显示样式

  Vector2 position{0.0f, 0.0f};          // 当前实时位置
  Vector2 random_spawn_position{};       // 普通敌人出生位置
  Vector2 spawn_position{position};      // 初始生成位置
  Vector2 target_player_pos{0.0f, 0.0f}; // 最近一次更新的玩家位置
  Vector2 velocity{0.0f, 0.0f};
  float move_speed{100.0f};
  float move_timer{0.0f};

  float frame_timer{0.0F};
  float behavior_timer{0.0F}; // enemy行为计时器
  SpellManager &spell_manager;
  std::uint64_t id{0}; // 穿透弹按编号识别目标，避免复用已死亡敌人的地址

  float hit_radius{ENEMY_HIT_RADIUS};
  float body_collision_radius{0.0f}; // 本体碰撞体积半径（<=0 表示无碰撞伤害）
  int contact_damage{0};             // 与玩家发生本体碰撞时的伤害
  float draw_scale{ENEMY_DRAW_SCALE};
  bool is_boss{false};
  int hp{100};
  int max_hp{100};

  Enemy(SpellManager &sm, Vector2 spawn_pos, int max_hp = 100,
        float move_speed = 100.0f, float hit_radius = ENEMY_HIT_RADIUS,
        bool is_boss = false);
  virtual ~Enemy() = default;

  void take_damage(int dmg);
  bool is_alive() const { return hp > 0; }
  auto get_center_position() const -> Vector2;
  float get_draw_width() const { return curr_frame_rec.width * draw_scale; }
  float get_draw_height() const { return curr_frame_rec.height * draw_scale; }
  float get_hit_radius() const { return hit_radius; }
  float get_body_collision_radius() const { return body_collision_radius; }
  int get_contact_damage() const { return contact_damage; }
  void clamp_to_screen(float margin_x = 0.0f, float max_y_ratio = 0.5f);
  virtual bool is_out_of_screen(float margin = 60.0f) const;

  virtual void draw(const Texture2D &texture) const;
  virtual void draw_hp() const {}
  virtual void update(Vector2 player_pos = {0.0f, 0.0f});

protected:
  // 子类重写此方法以实现各自独立的移动逻辑（默认静止）
  virtual void update_move(Vector2 player_pos, float dt) {}
  virtual void update_frame() {}
  virtual void update_attack() {}

  // 子类可复用的基础弹幕发射原语
  void evade_from(Vector2 player_pos, float speed, float dt,
                  float margin_x = 20.0f, float max_y_ratio = 0.65f);
  void fire_aimed_bullet(float speed,
                         Rectangle frame_rec = {412.0F, 211.0F, 24.0F, 24.0F},
                         float lifetime = -1.0F, bool homing = false,
                         float homing_turn_rate = 0.0F);
  void fire_ring_bullets(int count, float speed, float angle_offset = 0.0F,
                         Rectangle frame_rec = {412.0F, 211.0F, 24.0F, 24.0F});
};
class Normal_enemy_1 : public Enemy {
public:
  Normal_enemy_1(SpellManager &sm, Vector2 spawn_pos);

protected:
  void update_move(Vector2 player_pos, float dt) override;
  void update_frame() override;

private:
  float shoot_interval{1.0f};
  float evade_distance{280.0f};
  Vector2 wander_dir{1.0f, 0.0f};
  float wander_duration{1.5f};
  void pick_wander_dir();
  void update_attack() override;
};
class Normal_enemy_2 : public Enemy {
public:
  Normal_enemy_2(SpellManager &sm, Vector2 spawn_pos);

protected:
  void update_move(Vector2 player_pos, float dt) override;
  void update_frame() override;

private:
  enum class State { APPROACH, DASHING, COOLDOWN };

  State state{State::APPROACH};
  Vector2 dash_dir{0.0f, 1.0f};
  float dash_trigger_distance{200.0f};
  float dash_speed{320.0f};
  float dash_duration{1.0f};
  float dash_cooldown{0.60f};
  float shoot_interval{1.8f}; // enemy2的发射间隔
  void update_attack() override;
};
