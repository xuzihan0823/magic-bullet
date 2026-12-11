#ifndef TOUHOU_WAVE_MANAGER_H
#define TOUHOU_WAVE_MANAGER_H

#include "enemy_manager.h"
#include "raylib.h"

class WaveManager {
public:
  explicit WaveManager(EnemyManager &em);

  void start_wave(int wave_num, Vector2 player_pos);
  void update(Vector2 player_pos, float dt);
  void draw() const;

  bool is_wave_finished() const;
  bool has_next_wave() const { return current_wave < total_waves; }
  int get_current_wave() const { return current_wave; }
  int get_total_waves() const { return total_waves; }
  float get_remaining_time() const { return wave_timer; }

private:
  EnemyManager &enemy_manager;
  int current_wave{0};
  int total_waves{3};
  float wave_timer{0.0f};
  float spawn_timer{0.0f};
  float spawn_interval{4.0f};
  int cluster_size{2};
  bool boss_wave{false};

  void spawn_cluster(Vector2 player_pos);
  Vector2 pick_spawn_anchor(Vector2 player_pos, float min_distance = 260.0f,
                            float margin_x = 60.0f, float max_y_ratio = 0.5f,
                            float enemy_w = 50.0f, float enemy_h = 68.0f) const;
};

#endif
