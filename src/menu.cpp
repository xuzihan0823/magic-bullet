#include "menu.h"
#include "game_font.h"
#include "raylib.h"
void Menu::draw() const {
  Vector2 mouse = GetMousePosition(); // 获取鼠标位置向量
  float center_x = static_cast<float>(GetScreenWidth()) * 0.5f;

    game_font::draw_title_centered("MAGIC SHOOTING", center_x, 155.0f, 54.0f,
                                   GOLD);

  draw_button(make_center_btn(300), "START GAME", 24, mouse);
  draw_button(make_center_btn(380), "EXIT", 24, mouse);
}
Rectangle Menu::make_center_btn(float y, float w, float h) const {
  return {GetScreenWidth() / 2.0f - w / 2.0f, y, w, h};
}
void Menu::draw_button(Rectangle rect, const char *text, int font_size,
                       Vector2 mouse) const {
  bool hovered = CheckCollisionPointRec(mouse, rect); // 检测鼠标悬停
  Color bg = hovered ? Color{70, 90, 140, 255} : Color{40, 48, 78, 255};
  Color border = hovered ? GOLD : RAYWHITE;

  DrawRectangleRec(rect, bg);
  DrawRectangleLinesEx(rect, 2.0f, border);
  const Vector2 text_size = MeasureTextEx(game_font::ui_font(), text,
                                          static_cast<float>(font_size), 1.0f);
  const float text_x = rect.x + (rect.width - text_size.x) * 0.5f;
  const float text_y = rect.y + (rect.height - text_size.y) * 0.5f;
  game_font::draw_ui(text, text_x, text_y, static_cast<float>(font_size),
                     RAYWHITE);
}
MenuAction Menu::update() {
  // macOS 触控板轻点/按压时，IsMouseButtonReleased
  // 容易因按下抬起过快或手指微移而漏判； 改用 IsMouseButtonPressed
  // 即时响应，并补充回车/空格与 ESC 快捷键兜底
  const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
  const bool confirm_key = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);

    if (!clicked && !confirm_key) {
      return MenuAction::NONE;
    }

    Vector2 mouse = GetMousePosition();

      if ((clicked && CheckCollisionPointRec(mouse, make_center_btn(300))) ||
          confirm_key) {
        return MenuAction::START_GAME;
      }
      if (clicked && CheckCollisionPointRec(mouse, make_center_btn(380))) {
        return MenuAction::EXIT_GAME;
      }
      return MenuAction::NONE;
    }
