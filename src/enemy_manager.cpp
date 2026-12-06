#include "enemy_manager.h"
#include "raymath.h"
#include <limits>
#include <vector>

EnemyManager::EnemyManager(SpellManager &sm) : spell_manager{sm} {
  Image sprite_sheet = LoadImage("assets/enemies.png");
  texture = LoadTextureFromImage(sprite_sheet);
  UnloadImage(sprite_sheet);
}

EnemyManager::~EnemyManager() { UnloadTexture(texture); }

void EnemyManager::update(Vector2 player_pos) {
  for (auto &enemy : enemies) {
    if (enemy && enemy->is_alive()) {
      enemy->update(player_pos);
    }
  }

  // 清理已死亡（或后续可扩展为出界）的敌人
  std::erase_if(enemies, [](const std::unique_ptr<Enemy> &enemy) {
    return !enemy || !enemy->is_alive();
  });
}

void EnemyManager::draw() const {
  for (const auto &enemy : enemies) {
    if (enemy && enemy->is_alive()) {
      enemy->draw(texture);
    }
  }
}

void EnemyManager::clear() { enemies.clear(); }

Vector2 EnemyManager::get_nearest_enemy_pos(Vector2 from_pos) const {
  Vector2 nearest_pos{from_pos.x, 0.0f};
  float min_dist_sq = std::numeric_limits<float>::max();

  for (const auto &enemy : enemies) {
    if (!enemy || !enemy->is_alive()) {
      continue;
    }
    const Vector2 center = enemy->get_center_position();
    const float dist_sq = Vector2DistanceSqr(from_pos, center);
    if (dist_sq < min_dist_sq) {
      min_dist_sq = dist_sq;
      nearest_pos = center;
    }
  }

  return nearest_pos;
}
