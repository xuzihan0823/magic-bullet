#include "menu.h"
#include "raylib.h"
void Menu::draw() const {
  Vector2 mouse = GetMousePosition(); // 获取鼠标位置向量
  int sw = GetScreenWidth();

  if (current_page == Page::MAIN) {
    const char *title = "MAGIC SHOOTING";
    int title_w = MeasureText(title, 48);
    DrawText(title, (sw - title_w) / 2, 160, 48, GOLD);

    draw_button(make_center_btn(300), "START GAME", 24, mouse);
    draw_button(make_center_btn(380), "EXIT", 24, mouse);
  } else if (current_page == Page::LEVEL_SELECT) {
    const char *title = "SELECT LEVEL";
    int title_w = MeasureText(title, 40);
    DrawText(title, (sw - title_w) / 2, 140, 40, RAYWHITE);

    draw_button(make_center_btn(260), "LEVEL 1", 24, mouse);
    draw_button(make_center_btn(340), "BACK", 24, mouse);
  }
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
  int text_w = MeasureText(text, font_size);
  int text_x = static_cast<int>(rect.x + (rect.width - text_w) / 2.0f);
  int text_y = static_cast<int>(rect.y + (rect.height - font_size) / 2.0f);
  DrawText(text, text_x, text_y, font_size, RAYWHITE);
}
MenuAction Menu::update() {
  // 没点左键直接返回
  if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
    return MenuAction::NONE;
  }

  Vector2 mouse = GetMousePosition();

  if (current_page == Page::MAIN) {
    if (CheckCollisionPointRec(mouse, make_center_btn(300))) {
      current_page = Page::LEVEL_SELECT;
    } else if (CheckCollisionPointRec(mouse, make_center_btn(380))) {
      return MenuAction::EXIT_GAME;
    }
  } else if (current_page == Page::LEVEL_SELECT) {
    if (CheckCollisionPointRec(mouse, make_center_btn(260))) {
      selected_level = 1;
      return MenuAction::START_GAME;
    } else if (CheckCollisionPointRec(mouse, make_center_btn(340))) {
      current_page = Page::MAIN;
    }
  }
  return MenuAction::NONE;
}
