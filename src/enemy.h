#pragma once

#include "raylib.h"
#include "spell_manager.h"
#include <functional>

const float ENEMY_FRAME_WIDTH{70.0F};  // ENEMY图片宽度
const float ENEMY_FRAME_HEIGHT{70.0F}; // ENEMY图片高度
const float ENEMY_FRAME_START_X{10.0F};
const float ENEMY_FRAME_START_Y{35.0F};
const float ENEMY_FRAME_STRIDE{80.0F};

const float BOSS_FRAME_WIDTH{140.0F};
const float BOSS_FRAME_HEIGHT{140.0F};
constexpr int BOSS_FRAME_COUNT = 7;
constexpr int BOSS_SHEET_COLS = 5;

const float ENEMY1_FRAME_WIDTH{80.0F};
const float ENEMY1_FRAME_HEIGHT{124.0F};
constexpr int ENEMY1_FRAME_COUNT = 8;

const float ENEMY2_FRAME_WIDTH{90.0F};
const float ENEMY2_FRAME_HEIGHT{122.0F};
constexpr int ENEMY2_IDLE_FRAMES = 7;
constexpr int ENEMY2_DASH_FRAMES = 5;

static constexpr float ENEMY_HIT_RADIUS = 15.0f;
static constexpr float BOSS_HIT_RADIUS = 35.0f;

class Enemy {
public:
  int frame{0}; // 当前帧数
  Rectangle curr_frame_rec{ENEMY_FRAME_START_X, ENEMY_FRAME_START_Y,
                           ENEMY_FRAME_WIDTH,
                           ENEMY_FRAME_HEIGHT}; // 敌人显示样式

  Vector2 boss_position{
      static_cast<float>(GetScreenWidth() / 2 - ENEMY_FRAME_WIDTH / 2),
      ENEMY_FRAME_HEIGHT};
  Vector2 position{boss_position};       // 当前实时位置
  Vector2 random_spawn_position{};       // 普通敌人出生位置
  Vector2 spawn_position{boss_position}; // 初始生成位置
  Vector2 target_player_pos{0.0f, 0.0f}; // 最近一次更新的玩家位置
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
  // 普通敌人随机生成位置计算函数（远离玩家）
  static Vector2 enemy_position(Vector2 player_pos, float min_distance = 250.0f,
                                float margin_x = 40.0f,
                                float max_y_ratio = 0.45f);

  virtual void draw(const Texture2D &texture) const;
  virtual void draw_hp() const;
  virtual void update(Vector2 player_pos = {0.0f, 0.0f});

protected:
  // 子类重写此方法以实现各自独立的移动逻辑（默认静止）
  virtual void update_move(Vector2 player_pos, float dt) {}
  virtual void update_frame();

  void cool_down();

  float spell1_radian_degree{0.0F};
  int spell1_step{0};
  void cast_spell1();

  int spell2_count{0};
  void cast_spell2();
};
class Normal_enemy_1 : public Enemy {
public:
  Normal_enemy_1(SpellManager &sm, Vector2 spawn_pos);

protected:
  void update_move(Vector2 player_pos, float dt) override;
  void update_frame() override;

private:
  float shoot_interval{1.5f};
  float evade_distance{320.0f};
  void update_attack();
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
  float dash_trigger_distance{240.0f};
  float dash_speed{280.0f};
  float dash_duration{0.85f};
  float dash_cooldown{0.8f};
  float ring_interval{0.35f};
  void update_attack();
};
