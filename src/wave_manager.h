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
  struct WaveConfig {
    float duration;
    float spawn_interval;
    int cluster_size;
    int enemy2_chance; // 0~100
    int max_minions;
    bool has_boss;
  };

  EnemyManager &enemy_manager;
  int current_wave{0};
  int total_waves{5};
  float wave_timer{0.0f};
  float spawn_timer{0.0f};
  WaveConfig current_config{20.0f, 4.2f, 2, 0, 8, false};

  static const WaveConfig &get_wave_config(int wave_num);
  int count_alive_minions() const;
  bool has_alive_boss() const;
  void spawn_cluster(Vector2 player_pos);
  Vector2 pick_spawn_anchor(Vector2 player_pos, float min_distance = 260.0f,
                            float margin_x = 60.0f, float max_y_ratio = 0.5f,
                            float enemy_w = 50.0f, float enemy_h = 68.0f) const;
};

#endif
