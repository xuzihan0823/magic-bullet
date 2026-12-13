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
  game_font::draw_ui(std::format("Spells: {}", spells.size()).c_str(), 110.0f,
                     10.0f, 18.0f, LIGHTGRAY);
}
void SpellManager::add_spell(const Rectangle frame_rec, const Vector2 &position,
                             const Vector2 &velocity,
                             std::function<Vector2(Vector2)> update_func,
                             float rotation, bool from_player, float lifetime,
                             int damage, bool homing, int pierce,
                             float draw_scale, float homing_turn_rate,
                             bool persist_offscreen) {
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
  new_spell.homing_turn_rate =
      homing_turn_rate >= 0.0F ? homing_turn_rate : (from_player ? 5.5F : 0.0F);
  new_spell.pierce = pierce;
  new_spell.draw_scale = draw_scale;
  new_spell.persist_offscreen = persist_offscreen;
  spells.push_back(std::move(new_spell));
}
void Spell::update(
    const std::function<std::optional<Vector2>(Vector2)> &target_finder,
    std::optional<Vector2> player_pos) {
  const float dt = GetFrameTime();
  if (lifetime >= 0.0F) {
    lifetime -= dt;
    if (lifetime <= 0.0F) {
      alive = false;
      return;
    }
  }
  velocity = update_func(velocity);

  // 启用追踪的子弹：玩家弹追踪最近敌人，敌方弹追踪玩家
  if (homing && homing_turn_rate > 0.0F) {
    std::optional<Vector2> target;
    if (from_player && target_finder) {
      target = target_finder(position);
    } else if (!from_player) {
      target = player_pos;
    }
    if (target.has_value()) {
      const Vector2 desired = Vector2Subtract(*target, position);
      const float speed = Vector2Length(velocity);
      if (speed > 0.001F && Vector2LengthSqr(desired) > 1.0F) {
        const float curr_angle = std::atan2(velocity.y, velocity.x);
        const float target_angle = std::atan2(desired.y, desired.x);
        const float diff = std::remainder(target_angle - curr_angle, 2.0F * PI);
        const float max_step = homing_turn_rate * dt;
        const float new_angle =
            curr_angle + std::clamp(diff, -max_step, max_step);
        velocity = {std::cos(new_angle) * speed, std::sin(new_angle) * speed};
        if (from_player) {
          rotation = new_angle * RAD2DEG;
        }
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
    const std::function<std::optional<Vector2>(Vector2)> &target_finder,
    std::optional<Vector2> player_pos) {
  for (auto &spell : spells) {
    spell.update(target_finder, player_pos);
  }
  std::erase_if(spells, [](const Spell &s) {
    if (!s.alive) {
      return true;
    }
    if (s.persist_offscreen) {
      return false;
    }
    return s.position.x < -50 || s.position.x > GetScreenWidth() + 50 ||
           s.position.y < -50 || s.position.y > GetScreenHeight() + 50;
  }); // 对弹药的清除处理
}
