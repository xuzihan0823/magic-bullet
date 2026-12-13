#ifndef TOUHOU_WAVE_MANAGER_H
#define TOUHOU_WAVE_MANAGER_H

#include "enemy_manager.h"
#include "raylib.h"

class WaveManager {
public:
  struct WaveConfig {
    float duration;
    float spawn_interval;
    int cluster_size;
    int enemy2_chance; // 0~100
    int max_minions;
    bool has_boss;
    int spawn_zone_count; // 每次刷新同时挑选的刷新区域个数
  };

  explicit WaveManager(EnemyManager &em);

  static WaveConfig get_wave_config(float spawn_interval, int cluster_size,
                                    int enemy2_chance, float duration = 56.0f,
                                    int max_minions = 12,
                                    bool has_boss = false,
                                    int spawn_zone_count = 2);

  void start_wave(int level_num, Vector2 player_pos);
  void update(Vector2 player_pos, float dt);
  void draw() const;

  bool is_wave_finished() const;
  bool has_next_wave() const { return current_wave < total_waves; }
  int get_current_wave() const { return current_wave; }
  int get_total_waves() const { return total_waves; }
  float get_remaining_time() const { return wave_timer; }

private:
  EnemyManager &enemy_manager;
  int current_wave{0}; // 当前关卡编号（1..total_waves）
  int total_waves{2};  // 总关卡数（对应菜单 LEVEL 1 / LEVEL 2）
  int sub_wave{0};     // 当前关卡内已刷出的波次计数
  float wave_timer{0.0f};
  float spawn_timer{0.0f};
  WaveConfig current_config{56.0f, 7.0f, 3, 35, 12, false, 2};

  static WaveConfig get_level_config(int level_num);
  int count_alive_minions() const;
  bool has_alive_boss() const;
  void spawn_cluster(Vector2 player_pos);
  Vector2 pick_spawn_anchor(Vector2 player_pos, float min_distance = 200.0f,
                            float margin_x = 60.0f, float max_y_ratio = 0.5f,
                            float enemy_w = 50.0f, float enemy_h = 68.0f) const;
};

#endif
