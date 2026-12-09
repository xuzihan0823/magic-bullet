#ifndef TOUHOU_SPELL_MANAGER_H
#define TOUHOU_SPELL_MANAGER_H

#include "raylib.h"
#include <functional>
#include <vector>

struct Spell // 飞行子弹
{
  Rectangle frame_rec;
  Vector2 position;
  Vector2 velocity;
  float rotation{0.0F};
  bool from_player{false};
  bool alive{true};      // 判断飞弹是否还存在的
  float lifetime{-1.0F}; // < 0 表示飞出屏幕才消失，>= 0 表示倒计时结束消失
  std::function<Vector2(Vector2)> update_func;

  void update();
  void draw(const Texture2D &) const;
};
struct SpellManager {
  Texture2D texture;
  std::vector<Spell> spells;
  SpellManager();
  ~SpellManager();

  void update();
  void draw() const;
  void add_spell(Rectangle, const Vector2 &, const Vector2 &,
                 std::function<Vector2(Vector2)>, float rotation = 0.0F,
                 bool from_player = false, float lifetime = -1.0F);
};
#endif