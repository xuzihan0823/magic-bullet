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
  const Rectangle dest{position.x, position.y, get_draw_width(),
                       get_draw_height()};
  DrawTexturePro(texture, curr_frame_rec, dest, {0.0F, 0.0F}, 0.0F, WHITE);
}

void Enemy::take_damage(int dmg) {
  if (dmg <= 0) {
    return;
  }
  hp = std::max(0, hp - dmg);
}
auto Enemy::get_center_position() const -> Vector2 {
  return {position.x + get_draw_width() / 2.0F,
          position.y + get_draw_height() / 2.0F};
}
void Enemy::clamp_to_screen(float margin_x, float max_y_ratio) {
  const float max_x =
      static_cast<float>(GetScreenWidth()) - get_draw_width() - margin_x;
  const float max_y =
      static_cast<float>(GetScreenHeight()) * max_y_ratio - get_draw_height();
  position.x = std::clamp(position.x, margin_x, std::max(margin_x, max_x));
  position.y = std::clamp(position.y, 0.0f, std::max(0.0f, max_y));
}
bool Enemy::is_out_of_screen(float margin) const {
  return position.x < -get_draw_width() - margin ||
         position.x > static_cast<float>(GetScreenWidth()) + margin ||
         position.y < -get_draw_height() - margin ||
         position.y > static_cast<float>(GetScreenHeight()) + margin;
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
void Enemy::evade_from(Vector2 player_pos, float speed, float dt,
                       float margin_x, float max_y_ratio) {
  const Vector2 center = get_center_position();
  const Vector2 away = Vector2Subtract(center, player_pos);
  const float dist = Vector2Length(away);
  const Vector2 away_dir =
      dist > 0.001F ? Vector2Scale(away, 1.0F / dist) : Vector2{0.0F, -1.0F};

  // 1. 切向绕行分量：优先朝向活动区域中央一侧滑步，避免被逼进角落死锁
  const Vector2 arena_center{static_cast<float>(GetScreenWidth()) * 0.5F,
                             static_cast<float>(GetScreenHeight()) *
                                 (max_y_ratio * 0.5F)};
  const Vector2 to_arena = Vector2Subtract(arena_center, center);
  const Vector2 perp_ccw{-away_dir.y, away_dir.x};
  const Vector2 perp_cw{away_dir.y, -away_dir.x};
  const Vector2 strafe_dir =
      Vector2DotProduct(perp_ccw, to_arena) >= 0.0F ? perp_ccw : perp_cw;

  // 2. 边界软排斥力：靠近四面边界时平滑转向场内，不再贴墙卡死
  constexpr float wall_buffer = 120.0F;
  const float max_x =
      static_cast<float>(GetScreenWidth()) - get_draw_width() - margin_x;
  const float max_y =
      static_cast<float>(GetScreenHeight()) * max_y_ratio - get_draw_height();

  Vector2 wall_push{0.0F, 0.0F};
  if (position.x - margin_x < wall_buffer) {
    wall_push.x += (wall_buffer - (position.x - margin_x)) / wall_buffer;
  }
  if (max_x - position.x < wall_buffer) {
    wall_push.x -= (wall_buffer - (max_x - position.x)) / wall_buffer;
  }
  if (position.y < wall_buffer) {
    wall_push.y += (wall_buffer - position.y) / wall_buffer;
  }
  if (max_y - position.y < wall_buffer) {
    wall_push.y -= (wall_buffer - (max_y - position.y)) / wall_buffer;
  }

  Vector2 steer =
      Vector2Add(Vector2Scale(away_dir, 0.8F), Vector2Scale(strafe_dir, 0.65F));
  steer = Vector2Add(steer, Vector2Scale(wall_push, 1.6F));
  const float steer_len = Vector2Length(steer);
  const Vector2 dir =
      steer_len > 0.001F ? Vector2Scale(steer, 1.0F / steer_len) : strafe_dir;

  velocity = Vector2Scale(dir, speed);
  position = Vector2Add(position, Vector2Scale(velocity, dt));
  clamp_to_screen(margin_x, max_y_ratio);
}

// 瞄准玩家的弹幕
void Enemy::fire_aimed_bullet(float speed, Rectangle frame_rec, float lifetime,
                              bool homing, float homing_turn_rate) {
  const Vector2 center = get_center_position();
  const Vector2 delta = Vector2Subtract(target_player_pos, center);
  const Vector2 direction = Vector2LengthSqr(delta) > 0.0001F
                                ? Vector2Normalize(delta)
                                : Vector2{0.0F, 1.0F};

  const Vector2 spawn_pos = Vector2Add(center, Vector2Scale(direction, 16.0F));
  const Vector2 bullet_vel = Vector2Scale(direction, speed);
  auto update_func = [](Vector2 v) { return v; };
  spell_manager.add_spell(frame_rec, spawn_pos, bullet_vel, update_func, 0.0F,
                          false, lifetime, 0, homing, 0, 1.0F,
                          homing_turn_rate);
}
// 环形弹幕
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
    : Enemy(sm, spawn_pos, /*max_hp=*/5, /*move_speed=*/130.0f,
            /*hit_radius=*/14.0f, /*is_boss=*/false) {
  curr_frame_rec = {0.0F, 0.0F, ENEMY1_FRAME_WIDTH, ENEMY1_FRAME_HEIGHT};
  pick_wander_dir();
  behavior_update_func = [this]() { update_attack(); };
} // 远程怪

void Normal_enemy_1::pick_wander_dir() {
  const float angle = static_cast<float>(GetRandomValue(0, 359)) * DEG2RAD;
  wander_dir = {std::cos(angle), std::sin(angle)};
  wander_duration = static_cast<float>(GetRandomValue(12, 24)) * 0.1f;
  move_timer = 0.0f;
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
  const float dist = Vector2Distance(get_center_position(), player_pos);

  // 玩家进入逃跑判定范围时主动远离，否则在全图随机游荡
  if (dist < evade_distance) {
    evade_from(player_pos, move_speed, dt, 20.0F, 1.0F);
    return;
  }

  move_timer += dt;
  if (move_timer >= wander_duration) {
    pick_wander_dir();
  }

  const float max_x =
      static_cast<float>(GetScreenWidth()) - get_draw_width() - 20.0F;
  const float max_y = static_cast<float>(GetScreenHeight()) - get_draw_height();
  velocity = Vector2Scale(wander_dir, move_speed * 0.65F);
  position = Vector2Add(position, Vector2Scale(velocity, dt));

  // 碰到边界时反向折返，避免顶墙原地不动
  if (position.x <= 20.0F || position.x >= max_x) {
    wander_dir.x = -wander_dir.x;
  }
  if (position.y <= 0.0F || position.y >= max_y) {
    wander_dir.y = -wander_dir.y;
  }
  clamp_to_screen(20.0F, 1.0F);
}

void Normal_enemy_1::update_attack() {
  behavior_timer += GetFrameTime();
  if (behavior_timer < shoot_interval) {
    return;
  }
  behavior_timer = 0.0F;
  // 降低弹速并延长存活时间，形成滞留封路效果（直线无追踪）
  fire_aimed_bullet(115.0F, {412.0F, 211.0F, 24.0F, 24.0F}, 8.0F);
}

Normal_enemy_2::Normal_enemy_2(SpellManager &sm, Vector2 spawn_pos)
    : Enemy(sm, spawn_pos, /*max_hp=*/8, /*move_speed=*/90.0f,
            /*hit_radius=*/15.0f, /*is_boss=*/false) {
  body_collision_radius = 22.0f;
  contact_damage = 5;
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
} // 冲锋怪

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
  behavior_timer += GetFrameTime();
  if (behavior_timer < shoot_interval) {
    return;
  }
  behavior_timer = 0.0F;
  fire_aimed_bullet(220.0F);
}
