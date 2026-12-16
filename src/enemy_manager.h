#ifndef TOUHOU_ENEMY_MANAGER_H
#define TOUHOU_ENEMY_MANAGER_H

#include "boss_enemy.h"
#include "enemy.h"
#include "raylib.h"
#include "spell_manager.h"
#include <list>
#include <optional>
#include <vector>

class EnemyManager {
public:
  Texture2D texture;
  Texture2D boss_texture;
  Texture2D enemy1_texture;
  Texture2D enemy2_texture;
  SpellManager &spell_manager;

  explicit EnemyManager(SpellManager &sm);
  ~EnemyManager();

  // 禁止拷贝，避免 Texture2D 被重复卸载
  EnemyManager(const EnemyManager &) = delete;
  EnemyManager &operator=(const EnemyManager &) = delete;

  Normal_enemy_1 &spawn_ranged(Vector2 position);
  Normal_enemy_2 &spawn_charger(Vector2 position);
  BossEnemy &spawn_boss();
  const std::vector<Enemy *> &enemies() const { return active; }

  void update(Vector2 player_pos);
  void draw() const;
  void clear();
  bool empty() const { return active.empty(); }

  // 给 Player 自机瞄准提供最近敌人坐标（无存活敌人时返回 std::nullopt）
  std::optional<Vector2> get_nearest_enemy_pos(Vector2 from_pos) const;

private:
  // list 新增对象时不会改变已有对象的地址。active 只记录出场顺序。
  std::list<Normal_enemy_1> ranged;
  std::list<Normal_enemy_2> chargers;
  std::list<BossEnemy> bosses;
  std::vector<Enemy *> active;
  std::uint64_t next_id{1};
  void register_enemy(Enemy &enemy);
};

#endif
