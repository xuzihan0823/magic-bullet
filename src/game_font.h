#pragma once

#include "raylib.h"

namespace game_font {

void load();
void unload();

Font title_font();
Font ui_font();

float measure_title(const char *text, float font_size, float spacing = 1.5f);
float measure_ui(const char *text, float font_size, float spacing = 1.0f);

void draw_title(const char *text, float x, float y, float font_size,
                Color color, float spacing = 1.5f);
void draw_title_centered(const char *text, float center_x, float y,
                         float font_size, Color color, float spacing = 1.5f);

void draw_ui(const char *text, float x, float y, float font_size, Color color,
             float spacing = 1.0f);
void draw_ui_centered(const char *text, float center_x, float y,
                      float font_size, Color color, float spacing = 1.0f);

} // namespace game_font
