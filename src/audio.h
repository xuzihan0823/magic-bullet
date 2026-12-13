#pragma once

namespace game_audio {

enum class Sfx {
  Click,
  Shoot,
  Sniper,
  EnemyHit,
  EnemyKill,
  PlayerHit,
  WaveSpawn,
  Upgrade,
  Win,
  Lose,
  Count
};

void load();
void unload();
void play(Sfx sfx);
void update_bgm(float dt, bool in_battle, bool boss_wave);
void toggle_mute();
bool is_muted();

} // namespace game_audio
