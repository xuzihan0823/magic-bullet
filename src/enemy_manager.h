#ifndef TOUHOU_ENEMY_MANAGER_H
#define TOUHOU_ENEMY_MANAGER_H

#include "enemy.h"
#include "raylib.h"
#include "spell_manager.h"
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

class EnemyManager {
public:
  Texture2D texture;
  Texture2D boss_texture;
  Texture2D enemy1_texture;
  Texture2D enemy2_texture;
  SpellManager &spell_manager;
  std::vector<std::unique_ptr<Enemy>> enemies;

  explicit EnemyManager(SpellManager &sm);
  ~EnemyManager();

  // 禁止拷贝，避免 Texture2D 被重复卸载
  EnemyManager(const EnemyManager &) = delete;
  EnemyManager &operator=(const EnemyManager &) = delete;

  // 生成具体子类敌人（自动传入 spell_manager，例如 spawn<PatrolEnemy>(pos)）
  template <typename T, typename... Args> T *spawn(Args &&...args) {
    static_assert(std::is_base_of_v<Enemy, T>, "T must derive from Enemy");
    auto enemy =
        std::make_unique<T>(spell_manager, std::forward<Args>(args)...);
    T *raw_ptr = enemy.get();
    enemies.push_back(std::move(enemy));
    return raw_ptr;
  }

  void update(Vector2 player_pos);
  void draw() const;
  void clear();
  bool empty() const { return enemies.empty(); }

  // 给 Player 自机瞄准提供最近敌人坐标（无存活敌人时返回 std::nullopt）
  std::optional<Vector2> get_nearest_enemy_pos(Vector2 from_pos) const;
};

#endif
