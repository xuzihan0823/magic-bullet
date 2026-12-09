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

void SpellManager::draw() const {
  for (auto &spell : spells) {
    spell.draw(texture);
  }
  DrawText(std::format("Spells{}", spells.size()).c_str(), 500, 5, 20, BLACK);
}
void SpellManager::add_spell(const Rectangle frame_rec, const Vector2 &position,
                             const Vector2 &velocity,
                             std::function<Vector2(Vector2)> update_func,
                             float rotation, bool from_player,
                             float lifetime) {
                               Spell new_spell;
                               new_spell.frame_rec = frame_rec;
                               new_spell.position = position;
                               new_spell.velocity = velocity;
                               new_spell.update_func = update_func;
                               new_spell.from_player = from_player;
                               new_spell.rotation = rotation;
                               new_spell.lifetime = lifetime;
                               spells.push_back(new_spell);
                             }
                             void Spell::update() {
                               const float dt = GetFrameTime();
                               if (lifetime >= 0.0F) {
                                 lifetime -= dt;
                                 if (lifetime <= 0.0F) {
                                   alive = false;
                                   return;
                                 }
                               }
                               velocity = update_func(velocity);
                               auto scaled_velocity =
                                   Vector2Scale(velocity, dt);
                               position = Vector2Add(position, scaled_velocity);
                             }
                             void Spell::draw(const Texture2D &texture) const {
                               Rectangle dest{position.x, position.y,
                                              frame_rec.width,
                                              frame_rec.height};
                               Vector2 origin{frame_rec.width / 2.0F,
                                              frame_rec.height / 2.0F};
                               DrawTexturePro(texture, frame_rec, dest, origin,
                                              rotation, WHITE);
                             }
                             void SpellManager::update() {
                               for (auto &spell : spells) {
                                 spell.update();
                               }
                               std::erase_if(spells, [](const Spell &s) {
                                 return !s.alive || s.position.x < -50 ||
                                        s.position.x > GetScreenWidth() + 50 ||
                                        s.position.y < -50 ||
                                        s.position.y > GetScreenHeight() + 50;
                               }); // 对弹药的清除处理
                             }
