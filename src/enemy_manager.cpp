#include "enemy_manager.h"
#include "raymath.h"
#include <limits>
#include <vector>

EnemyManager::EnemyManager(SpellManager &sm) : spell_manager{sm} {
  Image sprite_sheet = LoadImage("assets/enemies.png");
  texture = LoadTextureFromImage(sprite_sheet);
  UnloadImage(sprite_sheet);

  Image boss_sheet = LoadImage("assets/boss.png");
  boss_texture = LoadTextureFromImage(boss_sheet);
  UnloadImage(boss_sheet);

  Image enemy1_sheet = LoadImage("assets/enemy1.png");
  enemy1_texture = LoadTextureFromImage(enemy1_sheet);
  UnloadImage(enemy1_sheet);

  Image enemy2_sheet = LoadImage("assets/enemy2.png");
  enemy2_texture = LoadTextureFromImage(enemy2_sheet);
  UnloadImage(enemy2_sheet);
}

EnemyManager::~EnemyManager() {
  UnloadTexture(texture);
  UnloadTexture(boss_texture);
  UnloadTexture(enemy1_texture);
  UnloadTexture(enemy2_texture);
}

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
      if (enemy->is_boss) {
        enemy->draw(boss_texture);
      } else if (dynamic_cast<const Normal_enemy_1 *>(enemy.get()) != nullptr) {
        enemy->draw(enemy1_texture);
      } else if (dynamic_cast<const Normal_enemy_2 *>(enemy.get()) != nullptr) {
        enemy->draw(enemy2_texture);
      } else {
        enemy->draw(texture);
      }
    }
  }
}

void EnemyManager::clear() { enemies.clear(); }

std::optional<Vector2>
EnemyManager::get_nearest_enemy_pos(Vector2 from_pos) const {
  std::optional<Vector2> nearest_pos;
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
