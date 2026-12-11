#include "upgrade_menu.h"
#include <algorithm>
#include <vector>

namespace {
constexpr float CARD_W = 240.0f;
constexpr float CARD_H = 160.0f;
constexpr float CARD_GAP = 36.0f;
constexpr float CARD_Y = 260.0f;

const std::array<UpgradeOption, 5> UPGRADE_POOL{{
    {"Swift Boots", "Move Speed +18%",
     [](Player &p) { p.stats.move_speed *= 1.18f; }},
    {"Rapid Fire", "Fire Rate +20%",
     [](Player &p) {
       p.stats.shoot_interval = std::max(0.05f, p.stats.shoot_interval * 0.8f);
     }},
    {"Power Shot", "Bullet Damage +1",
     [](Player &p) { p.stats.damage += 1; }},
    {"Long Reach", "Attack Range +70",
     [](Player &p) { p.stats.shoot_range += 70.0f; }},
    {"Vitality", "Max HP +25 & Heal 25",
     [](Player &p) {
       p.max_hp += 25;
       p.heal(25);
     }},
}};
} // namespace

UpgradeMenu::UpgradeMenu() { open(); }

void UpgradeMenu::open() {
  std::vector<int> indices{0, 1, 2, 3, 4};
  for (int i = static_cast<int>(indices.size()) - 1; i > 0; --i) {
    const int j = GetRandomValue(0, i);
    std::swap(indices[i], indices[j]);
  }
  choices = {UPGRADE_POOL[indices[0]], UPGRADE_POOL[indices[1]],
             UPGRADE_POOL[indices[2]]};
}

Rectangle UpgradeMenu::make_card_rect(int index) const {
  const float total_w = CARD_W * 3.0f + CARD_GAP * 2.0f;
  const float start_x = (static_cast<float>(GetScreenWidth()) - total_w) * 0.5f;
  return {start_x + static_cast<float>(index) * (CARD_W + CARD_GAP), CARD_Y,
          CARD_W, CARD_H};
}

bool UpgradeMenu::update(Player &player) {
  int picked = -1;
  if (IsKeyPressed(KEY_ONE)) {
    picked = 0;
  } else if (IsKeyPressed(KEY_TWO)) {
    picked = 1;
  } else if (IsKeyPressed(KEY_THREE)) {
    picked = 2;
  } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    const Vector2 mouse = GetMousePosition();
    for (int i = 0; i < 3; ++i) {
      if (CheckCollisionPointRec(mouse, make_card_rect(i))) {
        picked = i;
        break;
      }
    }
  }

  if (picked >= 0 && picked < 3) {
    choices[picked].apply(player);
    return true;
  }
  return false;
}

void UpgradeMenu::draw(const Player &player, int cleared_wave) const {
  const int screen_w = GetScreenWidth();
  const char *header =
      TextFormat("WAVE %d CLEARED! CHOOSE AN UPGRADE", cleared_wave);
  const int header_w = MeasureText(header, 32);
  DrawText(header, (screen_w - header_w) / 2, 160, 32, GOLD);

  const Vector2 mouse = GetMousePosition();
  for (int i = 0; i < 3; ++i) {
    const Rectangle card = make_card_rect(i);
    const bool hovered = CheckCollisionPointRec(mouse, card);
    DrawRectangleRec(card, hovered ? Color{55, 68, 110, 240}
                                   : Color{32, 40, 68, 230});
    DrawRectangleLinesEx(card, 2.5f, hovered ? GOLD : SKYBLUE);

    const char *key_hint = TextFormat("[%d]", i + 1);
    DrawText(key_hint, static_cast<int>(card.x) + 12,
             static_cast<int>(card.y) + 12, 18, GRAY);

    const int title_w = MeasureText(choices[i].title, 24);
    DrawText(choices[i].title,
             static_cast<int>(card.x + (CARD_W - title_w) * 0.5f),
             static_cast<int>(card.y) + 52, 24, RAYWHITE);

    const int desc_w = MeasureText(choices[i].desc, 18);
    DrawText(choices[i].desc,
             static_cast<int>(card.x + (CARD_W - desc_w) * 0.5f),
             static_cast<int>(card.y) + 98, 18, GREEN);
  }

  const char *stats_text = TextFormat(
      "HP: %d/%d  |  SPD: %.0f  |  DMG: %d  |  CD: %.2fs  |  RNG: %.0f",
      player.hp, player.max_hp, player.stats.move_speed, player.stats.damage,
      player.stats.shoot_interval, player.stats.shoot_range);
  const int stats_w = MeasureText(stats_text, 18);
  DrawText(stats_text, (screen_w - stats_w) / 2, 470, 18, LIGHTGRAY);
}
