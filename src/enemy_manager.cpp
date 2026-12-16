#include "enemy_manager.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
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

void EnemyManager::register_enemy(Enemy &enemy) {
  enemy.id = next_id++;
  active.push_back(&enemy);
}

Normal_enemy_1 &EnemyManager::spawn_ranged(Vector2 position) {
  auto &enemy = ranged.emplace_back(spell_manager, position);
  register_enemy(enemy);
  return enemy;
}

Normal_enemy_2 &EnemyManager::spawn_charger(Vector2 position) {
  auto &enemy = chargers.emplace_back(spell_manager, position);
  register_enemy(enemy);
  return enemy;
}

BossEnemy &EnemyManager::spawn_boss() {
  auto &enemy = bosses.emplace_back(spell_manager);
  register_enemy(enemy);
  return enemy;
}

static bool is_dead(const Enemy &enemy) { return !enemy.is_alive(); }

void EnemyManager::update(Vector2 player_pos) {
  for (auto &enemy : active) {
    if (enemy->is_alive()) {
      enemy->update(player_pos);
    }
  }

  // 敌人之间防重叠分离：两两检测间距，重叠时沿连线互相推开（Boss 不被小怪推动）
  const size_t n = active.size();
  for (size_t i = 0; i < n; ++i) {
    auto &a = active[i];
    if (!a->is_alive()) {
      continue;
    }
    const float ra =
        std::max(a->get_body_collision_radius(), a->get_hit_radius() * 1.5f);
    for (size_t j = i + 1; j < n; ++j) {
      auto &b = active[j];
      if (!b->is_alive()) {
        continue;
      }
      const float rb =
          std::max(b->get_body_collision_radius(), b->get_hit_radius() * 1.5f);
      const float min_dist = ra + rb;
      const Vector2 delta =
          Vector2Subtract(b->get_center_position(), a->get_center_position());
      const float dist_sq = Vector2LengthSqr(delta);
      if (dist_sq >= min_dist * min_dist) {
        continue;
      }
      const float dist = std::sqrt(dist_sq);
      const Vector2 dir = dist > 0.001f ? Vector2Scale(delta, 1.0f / dist)
                                        : Vector2{1.0f, 0.0f};
      const float overlap = min_dist - dist;

      if (a->is_boss && !b->is_boss) {
        b->position = Vector2Add(b->position, Vector2Scale(dir, overlap));
        b->clamp_to_screen(20.0f, 1.0f);
      } else if (b->is_boss && !a->is_boss) {
        a->position = Vector2Subtract(a->position, Vector2Scale(dir, overlap));
        a->clamp_to_screen(20.0f, 1.0f);
      } else {
        const Vector2 half_push = Vector2Scale(dir, overlap * 0.5f);
        a->position = Vector2Subtract(a->position, half_push);
        b->position = Vector2Add(b->position, half_push);
        a->clamp_to_screen(20.0f, a->is_boss ? 0.75f : 1.0f);
        b->clamp_to_screen(20.0f, b->is_boss ? 0.75f : 1.0f);
      }
    }
  }

  // 先移除索引中的指针，再销毁对应对象。
  const auto removed = std::erase_if(active, [](const Enemy *e) {
    return !e->is_alive();
  });
  if (removed > 0) {
    ranged.remove_if(is_dead);
    chargers.remove_if(is_dead);
    bosses.remove_if(is_dead);
  }
}

void EnemyManager::draw() const {
  for (const auto &enemy : active) {
    if (enemy->is_alive()) {
      if (enemy->is_boss) {
        enemy->draw(boss_texture);
      } else if (dynamic_cast<const Normal_enemy_1 *>(enemy) != nullptr) {
        enemy->draw(enemy1_texture);
      } else if (dynamic_cast<const Normal_enemy_2 *>(enemy) != nullptr) {
        enemy->draw(enemy2_texture);
      } else {
        enemy->draw(texture);
      }
    }
  }
}

void EnemyManager::clear() {
  active.clear();
  ranged.clear();
  chargers.clear();
  bosses.clear();
}

std::optional<Vector2>
EnemyManager::get_nearest_enemy_pos(Vector2 from_pos) const {
  std::optional<Vector2> nearest_pos;
  float min_dist_sq = std::numeric_limits<float>::max();

  for (const auto &enemy : active) {
    if (!enemy->is_alive()) {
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
