#include "game_font.h"

namespace game_font {
namespace {

Font g_title_font{};
Font g_ui_font{};
bool g_title_loaded = false;
bool g_ui_loaded = false;

Font load_smooth_font(const char *path, int base_size, bool &loaded_flag) {
  if (FileExists(path)) {
    Font font = LoadFontEx(path, base_size, nullptr, 0);
    if (font.texture.id != 0) {
      SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
      loaded_flag = true;
      return font;
    }
  }
  loaded_flag = false;
  return GetFontDefault();
}

} // namespace

void load() {
  g_title_font = load_smooth_font("assets/fonts/title.ttf", 64, g_title_loaded);
  g_ui_font = load_smooth_font("assets/fonts/ui.ttf", 48, g_ui_loaded);
}

void unload() {
  if (g_title_loaded) {
    UnloadFont(g_title_font);
    g_title_loaded = false;
  }
  if (g_ui_loaded) {
    UnloadFont(g_ui_font);
    g_ui_loaded = false;
  }
}

Font title_font() { return g_title_loaded ? g_title_font : GetFontDefault(); }

Font ui_font() { return g_ui_loaded ? g_ui_font : GetFontDefault(); }

float measure_title(const char *text, float font_size, float spacing) {
  return MeasureTextEx(title_font(), text, font_size, spacing).x;
}

float measure_ui(const char *text, float font_size, float spacing) {
  return MeasureTextEx(ui_font(), text, font_size, spacing).x;
}

void draw_title(const char *text, float x, float y, float font_size,
                Color color, float spacing) {
  DrawTextEx(title_font(), text, {x, y}, font_size, spacing, color);
}

void draw_title_centered(const char *text, float center_x, float y,
                         float font_size, Color color, float spacing) {
  const Vector2 size = MeasureTextEx(title_font(), text, font_size, spacing);
  DrawTextEx(title_font(), text, {center_x - size.x * 0.5f, y}, font_size,
             spacing, color);
}

void draw_ui(const char *text, float x, float y, float font_size, Color color,
             float spacing) {
  DrawTextEx(ui_font(), text, {x, y}, font_size, spacing, color);
}

void draw_ui_centered(const char *text, float center_x, float y,
                      float font_size, Color color, float spacing) {
  const Vector2 size = MeasureTextEx(ui_font(), text, font_size, spacing);
  DrawTextEx(ui_font(), text, {center_x - size.x * 0.5f, y}, font_size,
             spacing, color);
}

} // namespace game_font
