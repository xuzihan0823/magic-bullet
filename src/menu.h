#pragma once
#include "raylib.h"

enum class MenuAction { NONE, START_GAME, EXIT_GAME };

struct Menu {
  MenuAction update();
  void draw() const;
  Rectangle make_center_btn(float y, float w = 240.0f, float h = 52.0f) const;
  void draw_button(Rectangle rect, const char *text, int font_size,
                   Vector2 mouse) const;
};