#include "enemy.h"
#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

const float ENEMY_FRAME_TIME{0.3F};
const float ENEMY_COOLDOWN_TIME{3.0F};

Enemy::Enemy(SpellManager &sm)
    : spell_manager{sm}, behavior_update_func([this]() { cast_spell1(); }) {}

Enemy::Enemy(SpellManager &sm, Vector2 spawn_pos, int max_hp, float move_speed,
             float hit_radius, bool is_boss)
    : position{spawn_pos}, spawn_position{spawn_pos}, move_speed{move_speed},
      spell_manager{sm}, behavior_update_func([this]() { cast_spell1(); }),
      hit_radius{hit_radius}, is_boss{is_boss}, hp{max_hp}, max_hp{max_hp} {}

void Enemy::draw(const Texture2D &texture) const {
  DrawTextureRec(texture, curr_frame_rec, position, WHITE);
  draw_hp();
}

void Enemy::draw_hp() const {
  float ratio =
      max_hp > 0 ? static_cast<float>(std::max(0, hp)) / max_hp : 0.0f;

  if (!is_boss) {
    constexpr float bar_w = ENEMY_FRAME_WIDTH;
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
  return {position.x + ENEMY_FRAME_WIDTH / 2,
          position.y + ENEMY_FRAME_HEIGHT / 2};
}
void Enemy::clamp_to_screen(float margin_x, float max_y_ratio) {
  const float max_x = static_cast<float>(GetScreenWidth()) - ENEMY_FRAME_WIDTH -
                      margin_x;
  const float max_y =
      static_cast<float>(GetScreenHeight()) * max_y_ratio - ENEMY_FRAME_HEIGHT;
  position.x = std::clamp(position.x, margin_x, std::max(margin_x, max_x));
  position.y = std::clamp(position.y, 0.0f, std::max(0.0f, max_y));
}
bool Enemy::is_out_of_screen(float margin) const {
  return position.x < -ENEMY_FRAME_WIDTH - margin ||
         position.x > static_cast<float>(GetScreenWidth()) + margin ||
         position.y < -ENEMY_FRAME_HEIGHT - margin ||
         position.y > static_cast<float>(GetScreenHeight()) + margin;
}
void Enemy::update(Vector2 player_pos) {
  const float dt = GetFrameTime();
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
  behavior_timer += GetFrameTime();
  if (behavior_timer < 0.002F) {
    return;
  }
  const Vector2 direction{std::cos(spell1_radian_degree),
                          std::sin(spell1_radian_degree)};
  const Rectangle spell_frame_rec{380.0F, 211.0F, 24.0F, 24.0F};
  const Vector2 position{
      Vector2Add(get_center_position(), Vector2Scale(direction, 16))};
  const Vector2 velocity{Vector2Scale(direction, 300.0F)};
  auto update_func = [](Vector2 velocity) {
    return Vector2Length(velocity) > 50
               ? Vector2Scale(velocity, 1.0F - 0.5F * GetFrameTime())
               : velocity;
  };
  spell_manager.add_spell(spell_frame_rec, position, velocity, update_func);

  behavior_timer = 0.0F;
  spell1_radian_degree += 0.1F;
  if (spell1_radian_degree >= 21 * PI) {
    spell1_radian_degree = 0.0F;
    behavior_update_func = [this]() { cool_down(); };
  }
}
void Enemy::cast_spell2() {
  behavior_timer += GetFrameTime();
  if (behavior_timer < 0.02F) {
    return;
  }
  const Rectangle spell_frame_rec{412.0F, 211.0F, 24.0F, 24.0F};
  const Vector2 position{150.0f + spell2_count % 20 * 40.0F,
                         50.0F + spell2_count / 20 * 40.0F};

  const float random_angle =
      static_cast<float>(std::rand() / (RAND_MAX + 1.0)) * 2.0F * PI;
  const Vector2 velocity =
      Vector2Scale({std::cos(random_angle), std::sin(random_angle)}, 50.0F);
  auto update_func = [](Vector2 velocity) {
    return Vector2Scale(velocity, 1.0F + 0.5F * GetFrameTime());
  };

  spell_manager.add_spell(spell_frame_rec, position, velocity, update_func);

  behavior_timer = 0.0F;
  ++spell2_count;
  if (spell2_count >= 400) {
    spell2_count = 0;
    behavior_update_func = [this]() { cool_down(); };
  }
}
