#ifndef TOUHOU_UPGRADE_MENU_H
#define TOUHOU_UPGRADE_MENU_H

#include "Player.h"
#include "raylib.h"
#include <array>
#include <string>

enum class UpgradeType { Speed, FireRate, Damage, Range, Health };

struct UpgradeOption {
  UpgradeType type;
  int value;
  std::string title;
  std::string desc;
  Color accent_color{SKYBLUE};
  void apply(Player &player) const;
};

class UpgradeMenu {
public:
  UpgradeMenu();

  void open();
  // 返回 true 表示玩家已完成选择并生效
  bool update(Player &player);
  void draw(const Player &player, int cleared_wave) const;

private:
  std::array<UpgradeOption, 3> choices{};

  Rectangle make_card_rect(int index) const;
};

#endif
