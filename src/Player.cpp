#include "Player.h"
#include "audio.h"
#include "game_font.h"
#include "raylib.h"
#include "raymath.h"
#include "spell_manager.h"
#include <algorithm>
#include <cmath>
const float PLAYER_FRAME_TIME{0.3F}; // 规定每0.3秒才换动作
Player::Player(SpellManager &sm) : spell_manager{sm} {
  Image sprite_sheet = LoadImage("assets/character_and_spell.png");
  texture = LoadTextureFromImage(sprite_sheet); // 载入显存
  UnloadImage(sprite_sheet);
}
Player::~Player() {
  UnloadTexture(texture); // 析构函数，当player对象销毁将显存的贴图毁掉
}
void Player::draw() const {
  DrawTextureRec(texture, curr_frame_rec, position, WHITE);
  draw_hp();
}

void Player::draw_hp() const {
  constexpr float bar_w = 180.0f;
  constexpr float bar_h = 18.0f;
  constexpr float margin = 20.0f;

  float bar_x = static_cast<float>(GetScreenWidth()) - bar_w - margin;
  float bar_y = margin;

  float ratio =
      max_hp > 0 ? static_cast<float>(std::max(0, hp)) / max_hp : 0.0f;
  Color bar_color = GREEN;
  if (ratio <= 0.25f) {
    bar_color = RED;
  } else if (ratio <= 0.5f) {
    bar_color = GOLD;
  }

  game_font::draw_ui("HP", bar_x - 36.0f, bar_y - 1.0f, 20.0f, RAYWHITE);
  DrawRectangleRec({bar_x, bar_y, bar_w, bar_h}, Color{40, 48, 78, 220});
  DrawRectangleRec({bar_x, bar_y, bar_w * ratio, bar_h}, bar_color);
  DrawRectangleLinesEx({bar_x, bar_y, bar_w, bar_h}, 2.0f, RAYWHITE); // 边框

  const char *hp_text = TextFormat("%d / %d", std::max(0, hp), max_hp);
  const float text_w = game_font::measure_ui(hp_text, 16.0f);
  game_font::draw_ui(hp_text, bar_x + bar_w - text_w, bar_y + bar_h + 4.0f,
                     16.0f, RAYWHITE);
}

void Player::take_damage(int dmg) {
  if (dmg <= 0) {
    return;
  }
  hp = std::max(0, hp - dmg);
}
void Player::heal(int amount) {
  if (amount <= 0) {
    return;
  }
  hp = std::min(max_hp, hp + amount);
}
void Player::update(std::optional<Vector2> target_pos) {
  const float dt = GetFrameTime();
  timer += dt;
  shoot_timer += dt;
  sniper_timer += dt;
  update_frame();
  if (IsKeyDown(KEY_LEFT)) {
    position.x -= stats.move_speed * dt;
  }
  if (IsKeyDown(KEY_RIGHT)) {
    position.x += stats.move_speed * dt;
  }
  if (IsKeyDown(KEY_UP)) {
    position.y -= stats.move_speed * dt;
  }
  if (IsKeyDown(KEY_DOWN)) {
    position.y += stats.move_speed * dt;
  }
  clamp_to_screen();
  if (!target_pos.has_value()) {
    return;
  }
  const float dist_to_target =
      Vector2Distance(get_center_position(), *target_pos);
  if (shoot_timer >= stats.shoot_interval &&
      dist_to_target <= stats.shoot_range) {
    shoot(*target_pos);
    shoot_timer = 0.0f;
  }
  if (sniper_timer >= sniper_interval &&
      dist_to_target <= stats.shoot_range * 1.6f) {
    shoot_sniper(*target_pos);
    sniper_timer = 0.0f;
  }
}

void Player::shoot(Vector2 target_pos) {
  const Rectangle bullet_rec{344.0F, 253.0F, 32.0F, 20.0F};
  const Vector2 spawn_pos{position.x + PLAYER_FRAME_WIDTH / 2.0F, position.y};

  // 算从子弹出生点指向敌人的单位方向向量
  const Vector2 delta = Vector2Subtract(target_pos, spawn_pos);
  const Vector2 dir = Vector2LengthSqr(delta) > 0.0001F
                          ? Vector2Normalize(delta)
                          : Vector2{0.0F, -1.0F}; // 化为单位方向向量

  // 速度 = 方向 * 速率
  const Vector2 velocity = Vector2Scale(dir, 500.0F);

  // 原图弹头向右，用 atan 算出朝向目标的角度
  const float rotation = std::atan2(dir.y, dir.x) * RAD2DEG;

  auto update_func = [](Vector2 v) { return v; };
  spell_manager.add_spell(bullet_rec, spawn_pos, velocity, update_func,
                          rotation, true);
  game_audio::play(game_audio::Sfx::Shoot);
}

void Player::shoot_sniper(Vector2 target_pos) {
  // 从 character_and_spell.png 裁出的红橙色细长狙击魔法弹
  const Rectangle sniper_rec{84.0F, 193.0F, 56.0F, 6.0F};
  const Vector2 spawn_pos = get_center_position();

  const Vector2 delta = Vector2Subtract(target_pos, spawn_pos);
  const Vector2 dir = Vector2LengthSqr(delta) > 0.0001F
                          ? Vector2Normalize(delta)
                          : Vector2{0.0F, -1.0F};

  // 高速直线穿透弹：不追踪、1.5 倍基础伤害、可穿透 2 个敌人
  const Vector2 velocity = Vector2Scale(dir, 1200.0F);
  const float rotation = std::atan2(dir.y, dir.x) * RAD2DEG;
  auto update_func = [](Vector2 v) { return v; };
  spell_manager.add_spell(sniper_rec, spawn_pos, velocity, update_func,
                          rotation, /*from_player=*/true, /*lifetime=*/-1.0F,
                          /*damage=*/stats.damage * 1.5, /*homing=*/false,
                          /*pierce=*/2, /*draw_scale=*/1.3F);
  game_audio::play(game_audio::Sfx::Sniper);
}

void Player::clamp_to_screen() {
  const float max_x = static_cast<float>(GetScreenWidth()) - PLAYER_FRAME_WIDTH;
  const float max_y =
      static_cast<float>(GetScreenHeight()) - PLAYER_FRAME_HEIGHT;
  position.x = std::clamp(position.x, 0.0f, std::max(0.0f, max_x));
  position.y = std::clamp(position.y, 0.0f, std::max(0.0f, max_y));
}

void Player::update_frame() {
  if (timer >= PLAYER_FRAME_TIME) {
    frame = (frame + 1) % 4;
    curr_frame_rec.x = PLAYER_FRAME_START_X + frame * PLAYER_FRAME_WIDTH;
    timer = 0.0f;
  }
} // 动效的逻辑
