#include "wave_manager.h"
#include "boss_enemy.h"
#include "enemy.h"
#include "game_font.h"
#include "raymath.h"
#include <algorithm>
#include <array>
#include <cmath>

WaveManager::WaveManager(EnemyManager &em) : enemy_manager{em} {}

const WaveManager::WaveConfig &WaveManager::get_wave_config(int wave_num) {
  static constexpr std::array<WaveConfig, 5> kWaveConfigs{{
      // duration, spawn_interval, cluster_size, enemy2_chance, max_minions,
      // has_boss
      {20.0f, 4.2f, 2, 0, 8, false},   // Wave 1: 热身，纯 enemy1 远程怪
      {25.0f, 3.6f, 2, 40, 10, false}, // Wave 2: 引入 enemy2 冲撞怪（6:4）
      {30.0f, 3.2f, 3, 50, 12, false}, // Wave 3: 刷怪加快、每批 3 只
      {35.0f, 2.8f, 3, 60, 14, false}, // Wave 4: 高压混合波
      {60.0f, 5.5f, 2, 45, 5, true},   // Wave 5: Boss 战 + 低频少量小怪
  }};
  const int idx =
      std::clamp(wave_num - 1, 0, static_cast<int>(kWaveConfigs.size()) - 1);
  return kWaveConfigs[static_cast<size_t>(idx)];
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

void WaveManager::start_wave(int wave_num, Vector2 player_pos) {
  current_wave = std::clamp(wave_num, 1, total_waves);
  current_config = get_wave_config(current_wave);
  wave_timer = current_config.duration;
  spawn_timer = 0.0f;

  // 开局立刻刷第一批小怪；最终波额外刷出 Boss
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
  spawn_timer += dt;

  if (spawn_timer >= current_config.spawn_interval && wave_timer > 2.0f) {
    spawn_timer = 0.0f;
    spawn_cluster(player_pos);
  }
}

void WaveManager::draw() const {
  const int sec = static_cast<int>(std::ceil(std::max(0.0f, wave_timer)));
  const char *text =
      current_config.has_boss
          ? TextFormat("BOSS WAVE   %ds", sec)
          : TextFormat("WAVE %d / %d   %ds", current_wave, total_waves, sec);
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

  // 先在远离玩家的安全区域选一个集群中心点，再在其周围成块刷怪
  const Vector2 anchor = pick_spawn_anchor(player_pos);
  const float max_x = static_cast<float>(GetScreenWidth()) - 100.0f;
  const float max_y = static_cast<float>(GetScreenHeight()) * 0.55f;

  for (int i = 0; i < spawn_count; ++i) {
    const float offset_x = static_cast<float>(GetRandomValue(-45, 45));
    const float offset_y = static_cast<float>(GetRandomValue(-35, 35));
    const Vector2 pos{std::clamp(anchor.x + offset_x, 30.0f, max_x),
                      std::clamp(anchor.y + offset_y, 40.0f, max_y)};

    if (GetRandomValue(1, 100) <= current_config.enemy2_chance) {
      enemy_manager.spawn<Normal_enemy_2>(pos);
    } else {
      enemy_manager.spawn<Normal_enemy_1>(pos);
    }
  }
}
