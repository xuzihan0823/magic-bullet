#include "spell_manager.h"
#include "enemy_manager.h"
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
Spell &SpellManager::add_spell(Rectangle frame_rec, Vector2 position,
                               Vector2 velocity) {
  Spell &spell = spells.emplace_back();
  spell.frame_rec = frame_rec;
  spell.position = position;
  spell.velocity = velocity;
  return spell;
}

void Spell::update(std::optional<Vector2> target, Vector2 boss_center) {
  const float dt = GetFrameTime();
  if (lifetime >= 0.0F) {
    lifetime -= dt;
    if (lifetime <= 0.0F) {
      alive = false;
      return;
    }
  }
  switch (motion) {
  case SpellMotion::Orbit:
    // 每帧直接计算圆上的位置，不沿切线累加，半径不会越来越大。
    orbit_angle += 2.0F * dt;
    position = {boss_center.x + std::cos(orbit_angle) * orbit_radius,
                boss_center.y + std::sin(orbit_angle) * orbit_radius};
    return;
  case SpellMotion::Homing:
    if (target && homing_turn_rate > 0.0F) {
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
    break;
  case SpellMotion::Straight:
    break;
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
void SpellManager::update(const EnemyManager &enemies, Vector2 player_pos) {
  for (auto &spell : spells) {
    std::optional<Vector2> target;
    if (spell.motion == SpellMotion::Homing) {
      if (spell.from_player) {
        target = enemies.get_nearest_enemy_pos(spell.position);
      } else {
        target = player_pos;
      }
    }
    spell.update(target, boss_center);
  }
  std::erase_if(spells, [](const Spell &s) {
    if (!s.alive) {
      return true;
    }
    if (s.motion == SpellMotion::Orbit) {
      return false;
    }
    return s.position.x < -50 || s.position.x > GetScreenWidth() + 50 ||
           s.position.y < -50 || s.position.y > GetScreenHeight() + 50;
  }); // 对弹药的清除处理
}
