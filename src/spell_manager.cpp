#include "spell_manager.h"
#include "game_font.h"
#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <format>
SpellManager::SpellManager() {
  Image sprite_sheet = LoadImage("assets/character_and_spell.png");
  texture = LoadTextureFromImage(sprite_sheet);
  UnloadImage(sprite_sheet);
}
SpellManager::~SpellManager() { UnloadTexture(texture); } // 卸载贴图

void SpellManager::draw() const {
  for (auto &spell : spells) {
    spell.draw(texture);
  }
  game_font::draw_ui(std::format("Spells: {}", spells.size()).c_str(), 500.0f,
                     5.0f, 18.0f, LIGHTGRAY);
}
void SpellManager::add_spell(const Rectangle frame_rec, const Vector2 &position,
                             const Vector2 &velocity,
                             std::function<Vector2(Vector2)> update_func,
                             float rotation, bool from_player, float lifetime,
                             int damage, bool homing, int pierce,
                             float draw_scale) {
  Spell new_spell;
  new_spell.frame_rec = frame_rec;
  new_spell.position = position;
  new_spell.velocity = velocity;
  new_spell.update_func = update_func;
  new_spell.from_player = from_player;
  new_spell.rotation = rotation;
  new_spell.lifetime = lifetime;
  new_spell.damage = damage;
  new_spell.homing = homing;
  new_spell.pierce = pierce;
  new_spell.draw_scale = draw_scale;
  spells.push_back(std::move(new_spell));
}
void Spell::update(
    const std::function<std::optional<Vector2>(Vector2)> &target_finder) {
  const float dt = GetFrameTime();
  if (lifetime >= 0.0F) {
    lifetime -= dt;
    if (lifetime <= 0.0F) {
      alive = false;
      return;
    }
  }
  velocity = update_func(velocity);

  // 玩家魔法弹带轻微追踪：按受限角速度平滑转向最近敌人，并同步弹头朝向
  if (from_player && homing && target_finder) {
    if (const auto target = target_finder(position); target.has_value()) {
      const Vector2 desired = Vector2Subtract(*target, position);
      const float speed = Vector2Length(velocity);
      if (speed > 0.001F && Vector2LengthSqr(desired) > 1.0F) {
        constexpr float homing_turn_rate = 5.5F; // 弧度/秒，轻微平滑追踪
        const float curr_angle = std::atan2(velocity.y, velocity.x);
        const float target_angle = std::atan2(desired.y, desired.x);
        const float diff =
            std::remainder(target_angle - curr_angle, 2.0F * PI);
        const float max_step = homing_turn_rate * dt;
        const float new_angle =
            curr_angle + std::clamp(diff, -max_step, max_step);
        velocity = {std::cos(new_angle) * speed, std::sin(new_angle) * speed};
        rotation = new_angle * RAD2DEG;
      }
    }
  }

  auto scaled_velocity = Vector2Scale(velocity, dt);
  position = Vector2Add(position, scaled_velocity);
}
void Spell::draw(const Texture2D &texture) const {
  const float draw_w = frame_rec.width * draw_scale;
  const float draw_h = frame_rec.height * draw_scale;
  Rectangle dest{position.x, position.y, draw_w, draw_h};
  Vector2 origin{draw_w / 2.0F, draw_h / 2.0F};
  DrawTexturePro(texture, frame_rec, dest, origin, rotation, WHITE);
}
void SpellManager::update(
    const std::function<std::optional<Vector2>(Vector2)> &target_finder) {
  for (auto &spell : spells) {
    spell.update(target_finder);
  }
  std::erase_if(spells, [](const Spell &s) {
    return !s.alive || s.position.x < -50 ||
           s.position.x > GetScreenWidth() + 50 || s.position.y < -50 ||
           s.position.y > GetScreenHeight() + 50;
  }); // 对弹药的清除处理
}
