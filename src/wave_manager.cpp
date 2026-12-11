#include "wave_manager.h"
#include "boss_enemy.h"
#include "enemy.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

WaveManager::WaveManager(EnemyManager &em) : enemy_manager{em} {}

void WaveManager::start_wave(int wave_num, Vector2 player_pos) {
  current_wave = wave_num;
  spawn_timer = 0.0f;
  boss_wave = (current_wave >= total_waves);

  if (current_wave == 1) {
    wave_timer = 25.0f;
    spawn_interval = 4.2f;
    cluster_size = 2;
  } else if (current_wave == 2) {
    wave_timer = 30.0f;
    spawn_interval = 3.5f;
    cluster_size = 3;
  } else {
    wave_timer = 40.0f;
    spawn_interval = 4.8f;
    cluster_size = 2;
  }

  // 开局立刻刷第一批小怪；最终波额外刷出 Boss
  if (boss_wave) {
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

  if (spawn_timer >= spawn_interval && wave_timer > 2.0f) {
    spawn_timer = 0.0f;
    spawn_cluster(player_pos);
  }
}

void WaveManager::draw() const {
  const int sec = static_cast<int>(std::ceil(std::max(0.0f, wave_timer)));
  const char *text =
      TextFormat("WAVE %d / %d   %ds", current_wave, total_waves, sec);
  constexpr int font_size = 22;
  const int text_w = MeasureText(text, font_size);
  const int x = (GetScreenWidth() - text_w) / 2;
  const int y = 6;
  DrawText(text, x, y, font_size, sec <= 5 ? GOLD : RAYWHITE);
}

bool WaveManager::is_wave_finished() const { return wave_timer <= 0.0f; }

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
  // 先在远离玩家的安全区域选一个集群中心点，再在其周围成块刷怪
  const Vector2 anchor = pick_spawn_anchor(player_pos);
  const float max_x = static_cast<float>(GetScreenWidth()) - 100.0f;
  const float max_y = static_cast<float>(GetScreenHeight()) * 0.55f;

  for (int i = 0; i < cluster_size; ++i) {
    const float offset_x = static_cast<float>(GetRandomValue(-45, 45));
    const float offset_y = static_cast<float>(GetRandomValue(-35, 35));
    const Vector2 pos{std::clamp(anchor.x + offset_x, 30.0f, max_x),
                      std::clamp(anchor.y + offset_y, 40.0f, max_y)};

    // 第 1 波偏多远程怪，第 2 波起提高冲撞怪比例
    const int enemy2_chance = (current_wave == 1) ? 35 : 55;
    if (GetRandomValue(1, 100) <= enemy2_chance) {
      enemy_manager.spawn<Normal_enemy_2>(pos);
    } else {
      enemy_manager.spawn<Normal_enemy_1>(pos);
    }
  }
}
