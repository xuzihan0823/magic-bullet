#pragma once
#include "raylib.h"
#include "spell_manager.h"
#include <optional>

static constexpr float PLAYER_FRAME_START_X = 16.0F;
static constexpr float PLAYER_HIT_RADIUS = 3.0f;
static constexpr float PLAYER_SHOOT_SPECTRUM =
    420.0f; // 自动射击范围半径（像素）

struct PlayerStats {
  float move_speed{200.0f};
  float shoot_interval{0.15f};
  float shoot_range{PLAYER_SHOOT_SPECTRUM};
  int damage{4};
};
class Player {
public:
  Texture2D texture; // 玩家贴图
  Player(SpellManager &sm);
  ~Player();
  void draw() const;
  void update(std::optional<Vector2> target_pos);
  SpellManager &spell_manager;
  PlayerStats stats{};
  float shoot_timer = 0.0f;
  int hp{100};
  int max_hp{100};
  Vector2 get_center_position() const {
    return {position.x + 16.0f, position.y + 24.0f};
  }
  void take_damage(int dmg);
  void heal(int amount);
  bool is_alive() const { return hp > 0; }
  void draw_hp() const;

private:
  void update_frame();
  void clamp_to_screen();
  void shoot(Vector2 target_pos);
  void shoot_sniper(Vector2 target_pos);
  float sniper_timer = 0.0f;
  float sniper_interval = 2.5f;
  static constexpr float PLAYER_FRAME_WIDTH = 32.0f;
  static constexpr float PLAYER_FRAME_HEIGHT = 48.0f;

  Rectangle curr_frame_rec{PLAYER_FRAME_START_X, 16.0F, PLAYER_FRAME_WIDTH,
                           PLAYER_FRAME_HEIGHT};
  Vector2 position{464.0f, 600.0f}; // 默认放在底部中间
  float timer = 0.0f;

  int frame = 0;
};