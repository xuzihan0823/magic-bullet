#include "upgrade_menu.h"
#include <algorithm>
#include <vector>

namespace {
constexpr float CARD_W = 240.0f;
constexpr float CARD_H = 160.0f;
constexpr float CARD_GAP = 36.0f;
constexpr float CARD_Y = 260.0f;

Color roll_tier_color(int value, int min_val, int max_val) {
  const float ratio = max_val > min_val ? static_cast<float>(value - min_val) /
                                              (max_val - min_val)
                                        : 1.0f;
  if (ratio >= 0.75f) {
    return GOLD; // 高数值（金色）
  }
  if (ratio >= 0.4f) {
    return Color{190, 120, 255, 255}; // 中等数值（紫色）
  }
  return SKYBLUE; // 普通数值（蓝色）
}

UpgradeOption roll_option_by_type(int type_id) {
  switch (type_id) {
  case 0: {
    const int pct = GetRandomValue(10, 30);
    return {"Swift Boots", TextFormat("Move Speed +%d%%", pct),
            roll_tier_color(pct, 10, 30), [pct](Player &p) {
              p.stats.move_speed *= (1.0f + static_cast<float>(pct) / 100.0f);
            }}; // 移动速递
  }
  case 1: {
    const int pct = GetRandomValue(10, 30);
    return {"Rapid Fire", TextFormat("Fire Rate +%d%%", pct),
            roll_tier_color(pct, 10, 30), [pct](Player &p) {
              const float factor =
                  1.0f / (1.0f + static_cast<float>(pct) / 100.0f);
              p.stats.shoot_interval =
                  std::max(0.05f, p.stats.shoot_interval * factor);
            }}; // 射击速度
  }
  case 2: {
    const int dmg = GetRandomValue(1, 3);
    return {"Power Shot", TextFormat("Bullet Damage +%d", dmg),
            roll_tier_color(dmg, 1, 3),
            [dmg](Player &p) { p.stats.damage += dmg; }}; // 攻击
  }
  case 3: {
    const int rng = GetRandomValue(40, 120);
    return {"Long Reach", TextFormat("Attack Range +%d", rng),
            roll_tier_color(rng, 40, 120), [rng](Player &p) {
              p.stats.shoot_range += static_cast<float>(rng);
            }};
  } // 攻击范围
  default: {
    const int hp_gain = GetRandomValue(15, 45);
    return {"Vitality", TextFormat("Max HP +%d & Heal", hp_gain),
            roll_tier_color(hp_gain, 15, 45), [hp_gain](Player &p) {
              p.max_hp += hp_gain;
              p.heal(hp_gain);
            }}; // 回复生命
  }
  }
}
} // namespace

UpgradeMenu::UpgradeMenu() { open(); }

void UpgradeMenu::open() {
  std::vector<int> type_ids{0, 1, 2, 3, 4};
  for (int i = static_cast<int>(type_ids.size()) - 1; i > 0; --i) {
    const int j = GetRandomValue(0, i);
    std::swap(type_ids[i], type_ids[j]);
  }
  for (int i = 0; i < 3; ++i) {
    choices[i] = roll_option_by_type(type_ids[i]);
  }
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

  if (picked >= 0 && picked < 3 && choices[picked].apply) {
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
    DrawRectangleLinesEx(card, hovered ? 3.5f : 2.5f, choices[i].accent_color);

    const char *key_hint = TextFormat("[%d]", i + 1);
    DrawText(key_hint, static_cast<int>(card.x) + 12,
             static_cast<int>(card.y) + 12, 18, GRAY);

    const int title_w = MeasureText(choices[i].title.c_str(), 24);
    DrawText(choices[i].title.c_str(),
             static_cast<int>(card.x + (CARD_W - title_w) * 0.5f),
             static_cast<int>(card.y) + 52, 24, RAYWHITE);

    const int desc_w = MeasureText(choices[i].desc.c_str(), 18);
    DrawText(choices[i].desc.c_str(),
             static_cast<int>(card.x + (CARD_W - desc_w) * 0.5f),
             static_cast<int>(card.y) + 98, 18, choices[i].accent_color);
  }

  const char *stats_text = TextFormat(
      "HP: %d/%d  |  SPD: %.0f  |  DMG: %d  |  CD: %.2fs  |  RNG: %.0f",
      player.hp, player.max_hp, player.stats.move_speed, player.stats.damage,
      player.stats.shoot_interval, player.stats.shoot_range);
  const int stats_w = MeasureText(stats_text, 18);
  DrawText(stats_text, (screen_w - stats_w) / 2, 470, 18, LIGHTGRAY);
}
