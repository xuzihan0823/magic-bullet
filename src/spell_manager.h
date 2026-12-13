#ifndef TOUHOU_SPELL_MANAGER_H
#define TOUHOU_SPELL_MANAGER_H

#include "raylib.h"
#include <functional>
#include <optional>
#include <vector>

struct Spell // 飞行子弹
{
  Rectangle frame_rec;
  Vector2 position;
  Vector2 velocity;
  float rotation{0.0F};
  bool from_player{false};
  bool alive{true};      // 判断飞弹是否还存在的
  float lifetime{-1.0F}; // < 0 表示飞出屏幕才消失，>= 0 表示倒计时结束消失
  int damage{0};                // > 0 时使用独立伤害，否则使用 player.stats.damage
  bool homing{true};            // 是否启用追踪
  float homing_turn_rate{0.0F}; // 追踪角速度（弧度/秒）
  int pierce{0};                // 剩余穿透次数（0 表示命中即消失）
  float draw_scale{1.0F};
  bool persist_offscreen{false}; // true 时飞出屏幕边界也不自动清除（如 Boss 旋转弹幕）
  std::vector<const void *> hit_targets;
  std::function<Vector2(Vector2)> update_func;

  void update(
      const std::function<std::optional<Vector2>(Vector2)> &target_finder = {},
      std::optional<Vector2> player_pos = std::nullopt);
  void draw(const Texture2D &) const;
};
struct SpellManager {
  Texture2D texture;
  std::vector<Spell> spells;
  SpellManager();
  ~SpellManager();

  void update(
      const std::function<std::optional<Vector2>(Vector2)> &target_finder = {},
      std::optional<Vector2> player_pos = std::nullopt);
  void draw() const;
  void add_spell(Rectangle, const Vector2 &, const Vector2 &,
                 std::function<Vector2(Vector2)>, float rotation = 0.0F,
                 bool from_player = false, float lifetime = -1.0F,
                 int damage = 0, bool homing = true, int pierce = 0,
                 float draw_scale = 1.0F, float homing_turn_rate = -1.0F,
                 bool persist_offscreen = false);
};
#endif