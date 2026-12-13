#include "wave_manager.h"
#include "boss_enemy.h"
#include "enemy.h"
#include "game_font.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

WaveManager::WaveManager(EnemyManager &em) : enemy_manager{em} {}

WaveManager::WaveConfig
WaveManager::get_wave_config(float spawn_interval, int cluster_size,
                             int enemy2_chance, float duration, int max_minions,
                             bool has_boss) {
  return WaveConfig{
      .duration = std::max(1.0f, duration),
      .spawn_interval = std::max(0.5f, spawn_interval),
      .cluster_size = std::max(1, cluster_size),
      .enemy2_chance = std::clamp(enemy2_chance, 0, 100),
      .max_minions = std::max(1, max_minions),
      .has_boss = has_boss,
  };
}

WaveManager::WaveConfig WaveManager::get_level_config(int level_num) {
  if (level_num <= 1) {
    // 第 1 关：56 秒，每 7 秒刷一波（共 8 波），每波 3 只小怪，35% 冲撞怪
    return get_wave_config(/*spawn_interval=*/6.5f, /*cluster_size=*/4,
                           /*enemy2_chance=*/35, /*duration=*/56.0f,
                           /*max_minions=*/10000, /*has_boss=*/false);
  }
  // 第 2 关：56 秒，每 5.6 秒刷一波（共 10 波），每波 4 只小怪，55% 冲撞怪 +
  // Boss
  return get_wave_config(/*spawn_interval=*/5.6f, /*cluster_size=*/7,
                         /*enemy2_chance=*/55, /*duration=*/90.0f,
                         /*max_minions=*/10000, /*has_boss=*/true);
}

int WaveManager::count_alive_minions() const {
  int count = 0;
  for (const auto &enemy : enemy_manager.enemies) {
    if (enemy && enemy->is_alive() && !enemy->is_boss) {
      ++count;
    }
  }
  return count;
}

bool WaveManager::has_alive_boss() const {
  for (const auto &enemy : enemy_manager.enemies) {
    if (enemy && enemy->is_alive() && enemy->is_boss) {
      return true;
    }
  }
  return false;
}

void WaveManager::start_wave(int level_num, Vector2 player_pos) {
  current_wave = std::clamp(level_num, 1, total_waves);
  current_config = get_level_config(current_wave);
  wave_timer = current_config.duration;
  spawn_timer = 0.0f;
  sub_wave = 1;

  // 开局立刻刷第 1 波小怪；Boss 关同时刷出 Boss
  if (current_config.has_boss) {
    enemy_manager.spawn<BossEnemy>();
  }
  spawn_cluster(player_pos);
}

void WaveManager::update(Vector2 player_pos, float dt) {
  if (wave_timer <= 0.0f) {
    return;
  }

  wave_timer = std::max(0.0f, wave_timer - dt);
  if (wave_timer <= 0.0f) {
    return;
  }

  spawn_timer += dt;
  while (spawn_timer >= current_config.spawn_interval) {
    spawn_timer -= current_config.spawn_interval;
    ++sub_wave;
    spawn_cluster(player_pos);
  }
}

void WaveManager::draw() const {
  const int sec = static_cast<int>(std::ceil(std::max(0.0f, wave_timer)));
  const char *text = current_config.has_boss
                         ? TextFormat("LEVEL %d (BOSS)  |  WAVE %d  |  %ds",
                                      current_wave, sub_wave, sec)
                         : TextFormat("LEVEL %d / %d  |  WAVE %d  |  %ds",
                                      current_wave, total_waves, sub_wave, sec);
  game_font::draw_ui_centered(text, static_cast<float>(GetScreenWidth()) * 0.5f,
                              6.0f, 22.0f, sec <= 5 ? GOLD : RAYWHITE);
}

bool WaveManager::is_wave_finished() const {
  if (current_config.has_boss && !has_alive_boss()) {
    return true;
  }
  return wave_timer <= 0.0f;
}

Vector2 WaveManager::pick_spawn_anchor(Vector2 player_pos, float min_distance,
                                       float margin_x, float max_y_ratio,
                                       float enemy_w, float enemy_h) const {
  const int min_x = static_cast<int>(margin_x);
  const int max_x =
      std::max(min_x, static_cast<int>(GetScreenWidth() - enemy_w - margin_x));
  const int min_y = static_cast<int>(enemy_h * 0.5f);
  const int max_y = std::max(
      min_y, static_cast<int>(GetScreenHeight() * max_y_ratio - enemy_h));

  Vector2 best_pos{static_cast<float>(min_x), static_cast<float>(min_y)};
  float best_dist = -1.0f;

  // 最多尝试 20 次，优先返回满足 min_distance 的随机点；否则取最远候选点
  for (int i = 0; i < 20; ++i) {
    Vector2 candidate{static_cast<float>(GetRandomValue(min_x, max_x)),
                      static_cast<float>(GetRandomValue(min_y, max_y))};
    Vector2 candidate_center{candidate.x + enemy_w * 0.5f,
                             candidate.y + enemy_h * 0.5f};
    const float dist = Vector2Distance(candidate_center, player_pos);
    if (dist >= min_distance) {
      return candidate;
    }
    if (dist > best_dist) {
      best_dist = dist;
      best_pos = candidate;
    }
  }

  return best_pos;
}

void WaveManager::spawn_cluster(Vector2 player_pos) {
  const int remaining_slots =
      current_config.max_minions - count_alive_minions();
  if (remaining_slots <= 0) {
    return;
  }
  const int spawn_count =
      std::min(current_config.cluster_size, remaining_slots);

  // 同波次在全图多个不同位置同时刷怪：每只怪独立采样远离玩家且彼此分散的出生点
  const float min_x = 40.0f;
  const float max_x = static_cast<float>(GetScreenWidth()) - 100.0f;
  const float min_y = 40.0f;
  const float max_y = static_cast<float>(GetScreenHeight()) * 0.82f;
  constexpr float min_player_dist = 260.0f;
  constexpr float min_enemy_gap = 120.0f;

  for (int i = 0; i < spawn_count; ++i) {
    Vector2 best_pos = pick_spawn_anchor(player_pos);
    float best_score = -1.0f;

    for (int attempt = 0; attempt < 24; ++attempt) {
      const Vector2 candidate{
          static_cast<float>(
              GetRandomValue(static_cast<int>(min_x), static_cast<int>(max_x))),
          static_cast<float>(GetRandomValue(static_cast<int>(min_y),
                                            static_cast<int>(max_y)))};
      const Vector2 cand_center{candidate.x + 25.0f, candidate.y + 34.0f};
      const float player_dist = Vector2Distance(cand_center, player_pos);
      if (player_dist < min_player_dist) {
        continue;
      }

      float nearest_enemy = 1e9f;
      for (const auto &enemy : enemy_manager.enemies) {
        if (!enemy || !enemy->is_alive()) {
          continue;
        }
        nearest_enemy = std::min(
            nearest_enemy,
            Vector2Distance(cand_center, enemy->get_center_position()));
      }

      if (nearest_enemy >= min_enemy_gap) {
        best_pos = candidate;
        break;
      }
      if (nearest_enemy > best_score) {
        best_score = nearest_enemy;
        best_pos = candidate;
      }
    }

    if (GetRandomValue(1, 100) <= current_config.enemy2_chance) {
      enemy_manager.spawn<Normal_enemy_2>(best_pos);
    } else {
      enemy_manager.spawn<Normal_enemy_1>(best_pos);
    }
  }
}
