#include "spell_manager.h"
#include "raylib.h"
#include "raymath.h"
#include <format>
SpellManager::SpellManager() {
  Image sprite_sheet = LoadImage("assets/character_and_spell.png");
  texture = LoadTextureFromImage(sprite_sheet);
  UnloadImage(sprite_sheet);
}
SpellManager::~SpellManager() { UnloadTexture(texture); } // 卸载贴图
void SpellManager::update() {
  for (auto &spell : spells) {
    spell.update();
  }
}

void SpellManager::draw() const {
  for (auto &spell : spells) {
    spell.draw(texture);
  }
  DrawText(std::format("Spells{}", spells.size()).c_str(), 500, 5, 20, BLACK);
}
void SpellManager::add_spell(const Rectangle frame_rec, const Vector2 &position,
                             const Vector2 &velocity,
                             std::function<Vector2(Vector2)> update_func) {
  Spell new_spell;
  new_spell.frame_rec = frame_rec;
  new_spell.position = position;
  new_spell.velocity = velocity;
  new_spell.update_func = update_func;

  spells.push_back(new_spell);
}
void Spell::update() {
  velocity = update_func(velocity);
  auto scaled_velocity = Vector2Scale(velocity, GetFrameTime());
  position = Vector2Add(position, scaled_velocity);
}
void Spell::draw(const Texture2D &texture) const {
  DrawTextureRec(texture, frame_rec, position, WHITE);
}
