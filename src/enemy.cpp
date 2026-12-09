#include "enemy.h"
#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

Enemy::Enemy(SpellManager &sm, Vector2 spawn_pos, int max_hp, float move_speed,
             float hit_radius, bool is_boss)
    : position{spawn_pos},
      random_spawn_position{is_boss ? Vector2{0.0f, 0.0f} : spawn_pos},
      spawn_position{spawn_pos}, move_speed{move_speed}, spell_manager{sm},
      hit_radius{hit_radius}, is_boss{is_boss}, hp{max_hp}, max_hp{max_hp} {}

void Enemy::draw(const Texture2D &texture) const {
  DrawTextureRec(texture, curr_frame_rec, position, WHITE);
  draw_hp();
}

void Enemy::draw_hp() const {
  const float ratio =
      max_hp > 0 ? static_cast<float>(std::max(0, hp)) / max_hp : 0.0f;

  const float bar_w = curr_frame_rec.width;
  constexpr float bar_h = 6.0f;
  const float bar_x = position.x;
  const float bar_y = position.y - 10.0f;
  DrawRectangleRec({bar_x, bar_y, bar_w, bar_h}, Color{40, 48, 78, 220});
  DrawRectangleRec({bar_x, bar_y, bar_w * ratio, bar_h}, RED);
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
    frame = (frame + 1) % 4; // 循环播放四帧动画
    curr_frame_rec.x = ENEMY_FRAME_START_X + frame * ENEMY_FRAME_STRIDE;
    frame_timer = 0.0F;
  }
}

void Enemy::fire_aimed_bullet(float speed, Rectangle frame_rec) {
  const Vector2 center = get_center_position();
  const Vector2 delta = Vector2Subtract(target_player_pos, center);
  const Vector2 direction = Vector2LengthSqr(delta) > 0.0001F
                                ? Vector2Normalize(delta)
                                : Vector2{0.0F, 1.0F};

  const Vector2 spawn_pos = Vector2Add(center, Vector2Scale(direction, 16.0F));
  const Vector2 bullet_vel = Vector2Scale(direction, speed);
  auto update_func = [](Vector2 v) { return v; };
  spell_manager.add_spell(frame_rec, spawn_pos, bullet_vel, update_func);
}

void Enemy::fire_ring_bullets(int count, float speed, float angle_offset,
                              Rectangle frame_rec) {
  if (count <= 0) {
    return;
  }
  const Vector2 center = get_center_position();
  auto update_func = [](Vector2 v) { return v; };

  for (int i = 0; i < count; ++i) {
    const float angle =
        angle_offset + (2.0F * PI * static_cast<float>(i)) / count;
    const Vector2 direction{std::cos(angle), std::sin(angle)};
    const Vector2 spawn_pos =
        Vector2Add(center, Vector2Scale(direction, 16.0F));
    const Vector2 bullet_vel = Vector2Scale(direction, speed);
    spell_manager.add_spell(frame_rec, spawn_pos, bullet_vel, update_func);
  }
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
  fire_aimed_bullet(220.0F);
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
  fire_ring_bullets(12, 160.0F);
}
