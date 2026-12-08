#include "enemy.h"
#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

const float ENEMY_FRAME_TIME{0.3F};
const float ENEMY_COOLDOWN_TIME{3.0F};

Enemy::Enemy(SpellManager &sm)
    : curr_frame_rec{0.0F, 0.0F, BOSS_FRAME_WIDTH, BOSS_FRAME_HEIGHT},
      boss_position{static_cast<float>(GetScreenWidth()) / 2.0F -
                        BOSS_FRAME_WIDTH / 2.0F,
                    50.0F},
      position{boss_position}, spawn_position{boss_position},
      spell_manager{sm}, behavior_update_func([this]() { cast_spell1(); }),
      hit_radius{BOSS_HIT_RADIUS}, is_boss{true} {}

Enemy::Enemy(SpellManager &sm, Vector2 spawn_pos, int max_hp, float move_speed,
             float hit_radius, bool is_boss)
    : position{spawn_pos},
      random_spawn_position{is_boss ? Vector2{0.0f, 0.0f} : spawn_pos},
      spawn_position{spawn_pos}, move_speed{move_speed}, spell_manager{sm},
      behavior_update_func([this]() { cast_spell1(); }), hit_radius{hit_radius},
      is_boss{is_boss}, hp{max_hp}, max_hp{max_hp} {}

void Enemy::draw(const Texture2D &texture) const {
  DrawTextureRec(texture, curr_frame_rec, position, WHITE);
  draw_hp();
}

void Enemy::draw_hp() const {
  float ratio =
      max_hp > 0 ? static_cast<float>(std::max(0, hp)) / max_hp : 0.0f;

  if (!is_boss) {
    const float bar_w = curr_frame_rec.width;
    constexpr float bar_h = 6.0f;
    const float bar_x = position.x;
    const float bar_y = position.y - 10.0f;
    DrawRectangleRec({bar_x, bar_y, bar_w, bar_h}, Color{40, 48, 78, 220});
    DrawRectangleRec({bar_x, bar_y, bar_w * ratio, bar_h}, RED);
    return;
  }

  constexpr float bar_w = 320.0f;
  constexpr float bar_h = 16.0f;
  float bar_x =
      (static_cast<float>(GetScreenWidth()) - bar_w) / 2.0f; // 居中的血条
  constexpr float bar_y = 32.0f;

  DrawText("BOSS", static_cast<int>(bar_x) - 58, static_cast<int>(bar_y) - 2,
           20, RAYWHITE);
  DrawRectangleRec({bar_x, bar_y, bar_w, bar_h}, Color{40, 48, 78, 220});
  DrawRectangleRec({bar_x, bar_y, bar_w * ratio, bar_h}, RED);
  DrawRectangleLinesEx({bar_x, bar_y, bar_w, bar_h}, 2.0f, RAYWHITE);

  const char *hp_text = TextFormat("%d / %d", std::max(0, hp), max_hp);
  DrawText(hp_text, static_cast<int>(bar_x + bar_w) + 10,
           static_cast<int>(bar_y) - 1, 18, RAYWHITE);
}

void Enemy::take_damage(int dmg) {
  if (dmg <= 0) {
    return;
  }
  hp = std::max(0, hp - dmg);
}
auto Enemy::get_center_position() const -> Vector2 {
  return {position.x + curr_frame_rec.width / 2.0F,
          position.y + curr_frame_rec.height / 2.0F};
}
void Enemy::clamp_to_screen(float margin_x, float max_y_ratio) {
  const float max_x =
      static_cast<float>(GetScreenWidth()) - curr_frame_rec.width - margin_x;
  const float max_y = static_cast<float>(GetScreenHeight()) * max_y_ratio -
                      curr_frame_rec.height;
  position.x = std::clamp(position.x, margin_x, std::max(margin_x, max_x));
  position.y = std::clamp(position.y, 0.0f, std::max(0.0f, max_y));
}
bool Enemy::is_out_of_screen(float margin) const {
  return position.x < -ENEMY_FRAME_WIDTH - margin ||
         position.x > static_cast<float>(GetScreenWidth()) + margin ||
         position.y < -ENEMY_FRAME_HEIGHT - margin ||
         position.y > static_cast<float>(GetScreenHeight()) + margin;
}
Vector2 Enemy::enemy_position(Vector2 player_pos, float min_distance,
                              float margin_x, float max_y_ratio) {
  const int min_x = static_cast<int>(margin_x);
  const int max_x = std::max(
      min_x, static_cast<int>(GetScreenWidth() - ENEMY_FRAME_WIDTH - margin_x));
  const int min_y = static_cast<int>(ENEMY_FRAME_HEIGHT * 0.5f);
  const int max_y =
      std::max(min_y, static_cast<int>(GetScreenHeight() * max_y_ratio -
                                       ENEMY_FRAME_HEIGHT));

  Vector2 best_pos{static_cast<float>(min_x), static_cast<float>(min_y)};
  float best_dist = -1.0f;

  // 最多尝试 20 次，优先返回满足 min_distance 的随机点；否则取最远候选点
  for (int i = 0; i < 20; ++i) {
    Vector2 candidate{static_cast<float>(GetRandomValue(min_x, max_x)),
                      static_cast<float>(GetRandomValue(min_y, max_y))};
    Vector2 candidate_center{candidate.x + ENEMY_FRAME_WIDTH * 0.5f,
                             candidate.y + ENEMY_FRAME_HEIGHT * 0.5f};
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
void Enemy::update(Vector2 player_pos) {
  const float dt = GetFrameTime();
  target_player_pos = player_pos;
  update_frame();
  update_move(player_pos, dt);
  if (behavior_update_func) {
    behavior_update_func();
  }
}
void Enemy::update_frame() {
  frame_timer += GetFrameTime();
  if (frame_timer >= ENEMY_FRAME_TIME) {
    if (is_boss) {
      frame = (frame + 1) % BOSS_FRAME_COUNT;
      curr_frame_rec.x =
          static_cast<float>(frame % BOSS_SHEET_COLS) * BOSS_FRAME_WIDTH;
      curr_frame_rec.y =
          static_cast<float>(frame / BOSS_SHEET_COLS) * BOSS_FRAME_HEIGHT;
    } else {
      frame = (frame + 1) % 4; // 循环播放四帧动画
      curr_frame_rec.x = ENEMY_FRAME_START_X + frame * ENEMY_FRAME_STRIDE;
    }
    frame_timer = 0.0F;
  }
}
void Enemy::cool_down() {
  behavior_timer += GetFrameTime();
  if (behavior_timer < ENEMY_COOLDOWN_TIME) {
    return;
  }
  behavior_timer = 0.0F;
  if (std::rand() % 100 < 70) {
    behavior_update_func = [this]() { cast_spell1(); };

  } else {
    behavior_update_func = [this]() { cast_spell2(); };
  }
}
void Enemy::cast_spell1() {
  constexpr float skill_duration = 3.2F;
  constexpr float ring_interval = 0.65F;
  const float dt = GetFrameTime();
  const Vector2 center = get_center_position();

  // 1. 第一帧生成一条固定围绕 Boss 旋转的线性弹幕（像表针一样整条绕中心旋转）
  if (spell1_step == 0) {
    constexpr int line_count = 12;
    constexpr float start_radius = 45.0F;
    constexpr float radius_step = 26.0F;
    constexpr float angular_speed = 5.0F; // 旋转角速度（弧度/秒）
    const float base_angle = spell1_radian_degree;
    const Vector2 radial_dir{std::cos(base_angle), std::sin(base_angle)};
    const Vector2 tangent_dir{-radial_dir.y, radial_dir.x};
    const Rectangle line_frame_rec{380.0F, 211.0F, 24.0F, 24.0F};

    auto orbit_update_func = [angular_speed](Vector2 velocity) {
      return Vector2Rotate(velocity, angular_speed * GetFrameTime());
    };

    for (int i = 0; i < line_count; ++i) {
      const float radius = start_radius + static_cast<float>(i) * radius_step;
      const Vector2 spawn_pos =
          Vector2Add(center, Vector2Scale(radial_dir, radius));
      const Vector2 velocity =
          Vector2Scale(tangent_dir, angular_speed * radius);
      spell_manager.add_spell(line_frame_rec, spawn_pos, velocity,
                              orbit_update_func, 0.0F, false, skill_duration);
    }
    spell1_step = 1;
    behavior_timer = ring_interval; // 立即触发第一波环形弹幕
  }

  // 2. 旋转期间周期性发射环形弹幕作为配合
  behavior_timer += dt;
  if (behavior_timer >= ring_interval) {
    behavior_timer = 0.0F;
    constexpr int ring_count = 16;
    const float ring_offset = static_cast<float>(spell1_step) * 0.12F;
    const Rectangle ring_frame_rec{412.0F, 211.0F, 24.0F, 24.0F};
    auto ring_update_func = [](Vector2 velocity) { return velocity; };

    for (int i = 0; i < ring_count; ++i) {
      const float angle =
          ring_offset + (2.0F * PI * static_cast<float>(i)) / ring_count;
      const Vector2 direction{std::cos(angle), std::sin(angle)};
      const Vector2 spawn_pos =
          Vector2Add(center, Vector2Scale(direction, 16.0F));
      const Vector2 velocity = Vector2Scale(direction, 170.0F);
      spell_manager.add_spell(ring_frame_rec, spawn_pos, velocity,
                              ring_update_func);
    }
    ++spell1_step;
  }

  // 3. 持续时间结束后恢复冷却
  spell1_radian_degree += dt;
  if (spell1_radian_degree >= skill_duration) {
    spell1_step = 0;
    spell1_radian_degree = 0.0F;
    behavior_timer = 0.0F;
    behavior_update_func = [this]() { cool_down(); };
  }
}

void Enemy::cast_spell2() {
  const Vector2 center = get_center_position();
  const Vector2 delta = Vector2Subtract(target_player_pos, center);
  const Vector2 direction = Vector2LengthSqr(delta) > 0.0001F
                                ? Vector2Normalize(delta)
                                : Vector2{0.0F, 1.0F};

  const Rectangle spell_frame_rec{412.0F, 211.0F, 24.0F, 24.0F};
  const Vector2 spawn_pos = Vector2Add(center, Vector2Scale(direction, 16.0F));
  const Vector2 velocity = Vector2Scale(direction, 220.0F);
  // 保持匀速直线飞行，直到飞出屏幕由 SpellManager 自动清除
  auto update_func = [](Vector2 velocity) { return velocity; };

  spell_manager.add_spell(spell_frame_rec, spawn_pos, velocity, update_func);

  behavior_timer = 0.0F;
  spell2_count = 0;
  behavior_update_func = [this]() { cool_down(); };
}

Normal_enemy_1::Normal_enemy_1(SpellManager &sm, Vector2 spawn_pos)
    : Enemy(sm, spawn_pos, /*max_hp=*/30, /*move_speed=*/110.0f,
            /*hit_radius=*/22.0f, /*is_boss=*/false) {
  curr_frame_rec = {0.0F, 0.0F, ENEMY1_FRAME_WIDTH, ENEMY1_FRAME_HEIGHT};
  behavior_update_func = [this]() { update_attack(); };
}

void Normal_enemy_1::update_frame() {
  frame_timer += GetFrameTime();
  if (frame_timer >= ENEMY_FRAME_TIME) {
    frame = (frame + 1) % ENEMY1_FRAME_COUNT;
    curr_frame_rec.x = static_cast<float>(frame) * ENEMY1_FRAME_WIDTH;
    curr_frame_rec.y = 0.0F;
    frame_timer = 0.0F;
  }
}

void Normal_enemy_1::update_move(Vector2 player_pos, float dt) {
  const Vector2 away = Vector2Subtract(get_center_position(), player_pos);
  const float dist = Vector2Length(away);

  if (dist < evade_distance) {
    const Vector2 dir =
        dist > 0.001F ? Vector2Scale(away, 1.0F / dist) : Vector2{0.0F, -1.0F};
    velocity = Vector2Scale(dir, move_speed);
    position = Vector2Add(position, Vector2Scale(velocity, dt));
    clamp_to_screen(20.0F, 0.65F);
  } else {
    velocity = {0.0F, 0.0F};
  }
}

void Normal_enemy_1::update_attack() {
  behavior_timer += GetFrameTime();
  if (behavior_timer < shoot_interval) {
    return;
  }
  behavior_timer = 0.0F;

  const Vector2 center = get_center_position();
  const Vector2 delta = Vector2Subtract(target_player_pos, center);
  const Vector2 direction = Vector2LengthSqr(delta) > 0.0001F
                                ? Vector2Normalize(delta)
                                : Vector2{0.0F, 1.0F};

  const Rectangle spell_frame_rec{412.0F, 211.0F, 24.0F, 24.0F};
  const Vector2 spawn_pos = Vector2Add(center, Vector2Scale(direction, 16.0F));
  const Vector2 bullet_vel = Vector2Scale(direction, 220.0F);
  auto update_func = [](Vector2 v) { return v; };

  spell_manager.add_spell(spell_frame_rec, spawn_pos, bullet_vel, update_func);
}

Normal_enemy_2::Normal_enemy_2(SpellManager &sm, Vector2 spawn_pos)
    : Enemy(sm, spawn_pos, /*max_hp=*/45, /*move_speed=*/90.0f,
            /*hit_radius=*/24.0f, /*is_boss=*/false) {
  curr_frame_rec = {0.0F, 0.0F, ENEMY2_FRAME_WIDTH, ENEMY2_FRAME_HEIGHT};
  behavior_update_func = [this]() { update_attack(); };
}

void Normal_enemy_2::update_frame() {
  frame_timer += GetFrameTime();
  if (frame_timer >= ENEMY_FRAME_TIME) {
    if (state == State::DASHING) {
      frame = (frame + 1) % ENEMY2_DASH_FRAMES;
      curr_frame_rec.y = ENEMY2_FRAME_HEIGHT;
    } else {
      frame = (frame + 1) % ENEMY2_IDLE_FRAMES;
      curr_frame_rec.y = 0.0F;
    }
    curr_frame_rec.x = static_cast<float>(frame) * ENEMY2_FRAME_WIDTH;
    frame_timer = 0.0F;
  }
}

void Normal_enemy_2::update_move(Vector2 player_pos, float dt) {
  const Vector2 center = get_center_position();

  if (state == State::APPROACH) {
    const Vector2 delta = Vector2Subtract(player_pos, center);
    const float dist = Vector2Length(delta);
    const Vector2 dir =
        dist > 0.001F ? Vector2Scale(delta, 1.0F / dist) : Vector2{0.0F, 1.0F};

    velocity = Vector2Scale(dir, move_speed);
    position = Vector2Add(position, Vector2Scale(velocity, dt));
    clamp_to_screen(20.0F, 0.92F);

    if (dist <= dash_trigger_distance) {
      dash_dir = dir;
      move_timer = 0.0F;
      behavior_timer = ring_interval; // 冲撞开始时立即触发第一圈环形弹幕
      state = State::DASHING;
    }
  } else if (state == State::DASHING) {
    move_timer += dt;
    velocity = Vector2Scale(dash_dir, dash_speed);
    position = Vector2Add(position, Vector2Scale(velocity, dt));
    clamp_to_screen(20.0F, 0.92F);

    if (move_timer >= dash_duration) {
      move_timer = 0.0F;
      velocity = {0.0F, 0.0F};
      state = State::COOLDOWN;
    }
  } else {
    move_timer += dt;
    velocity = {0.0F, 0.0F};
    if (move_timer >= dash_cooldown) {
      move_timer = 0.0F;
      state = State::APPROACH;
    }
  }
}

void Normal_enemy_2::update_attack() {
  if (state != State::DASHING) {
    return;
  }

  behavior_timer += GetFrameTime();
  if (behavior_timer < ring_interval) {
    return;
  }
  behavior_timer = 0.0F;

  constexpr int ring_count = 12;
  const Vector2 center = get_center_position();
  const Rectangle ring_frame_rec{412.0F, 211.0F, 24.0F, 24.0F};
  auto ring_update_func = [](Vector2 v) { return v; };

  for (int i = 0; i < ring_count; ++i) {
    const float angle = (2.0F * PI * static_cast<float>(i)) / ring_count;
    const Vector2 dir{std::cos(angle), std::sin(angle)};
    const Vector2 spawn_pos = Vector2Add(center, Vector2Scale(dir, 16.0F));
    const Vector2 bullet_vel = Vector2Scale(dir, 160.0F);
    spell_manager.add_spell(ring_frame_rec, spawn_pos, bullet_vel,
                            ring_update_func);
  }
}
