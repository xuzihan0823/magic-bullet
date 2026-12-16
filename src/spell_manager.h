#ifndef TOUHOU_SPELL_MANAGER_H
#define TOUHOU_SPELL_MANAGER_H

#include "raylib.h"
#include <cstdint>
#include <optional>
#include <vector>

class EnemyManager;

enum class SpellMotion { Straight, Homing, Orbit };

struct Spell
{
  Rectangle frame_rec;
  Vector2 position;
  Vector2 velocity;
  float rotation{0.0F};
  bool from_player{false};
  bool alive{true};      // 判断飞弹是否还存在的
  float lifetime{-1.0F}; // < 0 表示飞出屏幕才消失，>= 0 表示倒计时结束消失
  int damage{0};                // > 0 时使用独立伤害，否则使用 player.stats.damage
  SpellMotion motion{SpellMotion::Straight};
  float homing_turn_rate{0.0F}; // 追踪角速度（弧度/秒）
  int pierce{0};                // 剩余穿透次数（0 表示命中即消失）
  float draw_scale{1.0F};
  float orbit_radius{0.0F};
  float orbit_angle{0.0F}; // 弧度
  std::vector<std::uint64_t> hit_targets;

  void update(std::optional<Vector2> target, Vector2 boss_center);
  void draw(const Texture2D &) const;
};
struct SpellManager {
  Texture2D texture;
  std::vector<Spell> spells;
  SpellManager();
  ~SpellManager();

  Vector2 boss_center{}; // 当前关卡只有一个首领，每帧只需复制一次中心坐标。
  void update(const EnemyManager &enemies, Vector2 player_pos);
  void draw() const;
  Spell &add_spell(Rectangle frame_rec, Vector2 position, Vector2 velocity);
};
#endif