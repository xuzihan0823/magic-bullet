#include "boss_enemy.h"
#include "game_font.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
constexpr float BOSS_COOLDOWN_TIME{3.0F};
} // namespace

BossEnemy::BossEnemy(SpellManager &sm)
    : Enemy(sm,
            Vector2{static_cast<float>(GetScreenWidth()) / 2.0F -
                        BOSS_FRAME_WIDTH * BOSS_DRAW_SCALE / 2.0F,
                    50.0F},
            /*max_hp=*/100, /*move_speed=*/85.0F,
            /*hit_radius=*/BOSS_HIT_RADIUS, /*is_boss=*/true) {
  draw_scale = BOSS_DRAW_SCALE;
  body_collision_radius = 34.0f;
  contact_damage = 10;
  curr_frame_rec = {0.0F, 0.0F, BOSS_FRAME_WIDTH, 127.0F};
  behavior_update_func = [this]() { cast_spell1(); };
}

void BossEnemy::draw(const Texture2D &texture) const {
  const float y_offset = (frame < BOSS_SHEET_COLS) ? 11.0F * draw_scale : 0.0F;
  const Rectangle dest{position.x, position.y + y_offset, get_draw_width(),
                       get_draw_height()};
  DrawTexturePro(texture, curr_frame_rec, dest, {0.0F, 0.0F}, 0.0F, WHITE);
  draw_hp();
}

void BossEnemy::draw_hp() const {
  constexpr float bar_w = 320.0f;
  constexpr float bar_h = 16.0f;
  const float bar_x =
      (static_cast<float>(GetScreenWidth()) - bar_w) / 2.0f; // 居中的血条
  constexpr float bar_y = 32.0f;

  const float ratio =
      max_hp > 0 ? static_cast<float>(std::max(0, hp)) / max_hp : 0.0f;

  const float boss_label_w = game_font::measure_title("BOSS", 22.0f);
  game_font::draw_title("BOSS", bar_x - boss_label_w - 10.0f, bar_y - 4.0f,
                        22.0f, GOLD);
  DrawRectangleRec({bar_x, bar_y, bar_w, bar_h}, Color{40, 48, 78, 220});
  DrawRectangleRec({bar_x, bar_y, bar_w * ratio, bar_h}, RED);
  DrawRectangleLinesEx({bar_x, bar_y, bar_w, bar_h}, 2.0f, RAYWHITE);

  const char *hp_text = TextFormat("%d / %d", std::max(0, hp), max_hp);
  game_font::draw_ui(hp_text, bar_x + bar_w + 10.0f, bar_y - 1.0f, 18.0f,
                     RAYWHITE);
}

void BossEnemy::update_frame() {
  frame_timer += GetFrameTime();
  if (frame_timer >= BOSS_FRAME_TIME) {
    frame = (frame + 1) % BOSS_FRAME_COUNT;
    const int col = frame % BOSS_SHEET_COLS;
    const int row = frame / BOSS_SHEET_COLS;
    curr_frame_rec.x = static_cast<float>(col) * BOSS_FRAME_WIDTH;
    if (row == 0) {
      curr_frame_rec.y = 0.0F;
      curr_frame_rec.height = 127.0F;
    } else {
      curr_frame_rec.y = 143.0F;
      curr_frame_rec.height = 137.0F;
    }
    frame_timer -= BOSS_FRAME_TIME;
  }
}

void BossEnemy::cool_down() {
  behavior_timer += GetFrameTime();
  if (behavior_timer < BOSS_COOLDOWN_TIME) {
    return;
  }
  behavior_timer = 0.0F;
  if (std::rand() % 100 < 70) {
    behavior_update_func = [this]() { cast_spell1(); };
  } else {
    behavior_update_func = [this]() { cast_spell2(); };
  }
}

void BossEnemy::cast_spell1() {
  constexpr float skill_duration = 3.2F; // 旋转弹幕的持续时间
  constexpr float ring_interval = 0.65F; // 环形弹幕发射间隔
  const float dt = GetFrameTime();
  const Vector2 center = get_center_position();
  *orbit_center = center;

  // 1. 第一帧生成一条固定围绕 Boss 旋转的线性弹幕（像表针一样整条绕中心旋转）
  if (spell1_step == 0) {
    constexpr int line_count = 12;
    constexpr float start_radius = 45.0F;
    constexpr float radius_step = 26.0F;
    constexpr float angular_speed = 3.0F; // 旋转角速度（弧度/秒）
    const float base_angle = spell1_radian_degree;
    const Vector2 radial_dir{std::cos(base_angle), std::sin(base_angle)};
    const Vector2 tangent_dir{-radial_dir.y, radial_dir.x};
    const Rectangle line_frame_rec{380.0F, 211.0F, 24.0F, 24.0F};

    for (int i = 0; i < line_count; ++i) {
      const float radius = start_radius + static_cast<float>(i) * radius_step;
      const Vector2 spawn_pos =
          Vector2Add(center, Vector2Scale(radial_dir, radius));
      const Vector2 init_velocity =
          Vector2Scale(tangent_dir, angular_speed * radius);

      auto orbit_update_func = [angular_speed, radius, angle = base_angle,
                                center_ptr = orbit_center,
                                prev_center = center](Vector2) mutable {
        const float frame_dt = GetFrameTime();
        angle += angular_speed * frame_dt;
        const Vector2 tangent{-std::sin(angle), std::cos(angle)};
        const Vector2 orbit_vel = Vector2Scale(tangent, angular_speed * radius);

        const Vector2 curr_center = *center_ptr;
        Vector2 follow_vel{0.0F, 0.0F};
        if (frame_dt > 0.0001F) {
          follow_vel = Vector2Scale(Vector2Subtract(curr_center, prev_center),
                                    1.0F / frame_dt);
        }
        prev_center = curr_center;
        return Vector2Add(orbit_vel, follow_vel);
      };

      spell_manager.add_spell(line_frame_rec, spawn_pos, init_velocity,
                              orbit_update_func, 0.0F, false, skill_duration);
    }
    spell1_step = 1;
    behavior_timer = ring_interval; // 立即触发第一波环形弹幕
  }

  // 2. 旋转期间周期性发射环形弹幕作为配合
  behavior_timer += dt;
  if (behavior_timer >= ring_interval) {
    behavior_timer = 0.0F;
    const float ring_offset = static_cast<float>(spell1_step) * 0.12F;
    fire_ring_bullets(16, 170.0F, ring_offset);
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
} // boss专有的弹幕

void BossEnemy::cast_spell2() {
  fire_aimed_bullet(220.0F);

  behavior_timer = 0.0F;
  spell2_count = 0;
  behavior_update_func = [this]() { cool_down(); };
}
void BossEnemy::update_move(Vector2 player_pos, float dt) {
  state = (hp > 50) ? State::APPROACH : State::ESCAPE;
  const Vector2 center = get_center_position();

  if (state == State::APPROACH) {
    const Vector2 delta = Vector2Subtract(player_pos, center);
    const float dist = Vector2Length(delta);
    const Vector2 dir =
        dist > 0.001F ? Vector2Scale(delta, 1.0F / dist) : Vector2{0.0F, 1.0F};

    velocity = Vector2Scale(dir, move_speed);
    position = Vector2Add(position, Vector2Scale(velocity, dt));
    clamp_to_screen(20.0F, 0.75F);
  } else {
    evade_from(player_pos, move_speed * 1.25F, dt, 20.0F, 0.65F);
  }
}
