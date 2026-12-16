#ifndef TOUHOU_BOSS_ENEMY_H
#define TOUHOU_BOSS_ENEMY_H

#include "enemy.h"

const float BOSS_FRAME_WIDTH{132.0F};
const float BOSS_FRAME_HEIGHT{137.0F};
constexpr float BOSS_DRAW_SCALE{0.65F};
constexpr float BOSS_FRAME_TIME{0.12F};
constexpr int BOSS_FRAME_COUNT = 7;
constexpr int BOSS_SHEET_COLS = 5;
static constexpr float BOSS_HIT_RADIUS = 24.0f;

class BossEnemy : public Enemy {
public:
  explicit BossEnemy(SpellManager &sm);

  void draw(const Texture2D &texture) const override;
  void draw_hp() const override;

protected:
  void update_frame() override;
  void update_attack() override;
  void update_move(Vector2 player_pos, float dt) override;

private:
  float spell1_radian_degree{0.0F};
  int spell1_step{0};
  int spell2_count{0};
  enum class State { APPROACH, ESCAPE };
  State state{State::APPROACH};
  enum class Attack { Ring, Aimed, Cooldown };
  Attack attack{Attack::Ring};

  void cool_down();
  void cast_spell1();
  void cast_spell2();
};

#endif
