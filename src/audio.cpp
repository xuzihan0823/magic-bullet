#include "audio.h"
#include "raylib.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace game_audio {
namespace {

bool g_ready = false;
bool g_muted = false;
int g_beat = 0;
float g_until_beat = 0.0f;
std::array<Sound, static_cast<size_t>(Sfx::Count)> g_sfx{};
std::array<Sound, 6> g_notes{};

Sound make_tone(float start_hz, float end_hz, float seconds, float volume,
                float decay = 3.5f) {
  constexpr unsigned rate = 24000;
  const unsigned count = static_cast<unsigned>(seconds * rate);
  std::vector<short> pcm(count);
  float phase = 0.0f;
  for (unsigned i = 0; i < count; ++i) {
    const float u = static_cast<float>(i) / static_cast<float>(count);
    phase += (start_hz + (end_hz - start_hz) * u) * 2.0f * PI / rate;
    const float env =
        std::min(1.0f, u * 45.0f) * std::exp(-decay * u) * (1.0f - u);
    const float wave = 0.75f * std::sin(phase) +
                       0.17f * std::sin(phase * 2.003f) +
                       0.08f * std::sin(phase * 3.0f);
    pcm[i] = static_cast<short>(32000.0f * env * wave);
  }
  Sound sound = LoadSoundFromWave(Wave{count, rate, 16, 1, pcm.data()});
  if (sound.frameCount > 0) {
    SetSoundVolume(sound, volume);
  }
  return sound;
}

Sound make_magic_shoot(float volume) {
  constexpr unsigned rate = 24000;
  constexpr float seconds = 0.085f;
  const unsigned count = static_cast<unsigned>(seconds * rate);
  std::vector<short> pcm(count);
  float phase1 = 0.0f;
  float phase2 = 0.0f;
  for (unsigned i = 0; i < count; ++i) {
    const float u = static_cast<float>(i) / static_cast<float>(count);
    // 轻快柔和的魔法晶莹音：高频轻微上扬再回落 + 泛音闪烁，不刺耳
    const float f1 = 980.0f * std::pow(0.62f, u);
    const float f2 = 1480.0f * std::pow(0.75f, u);
    phase1 += f1 * 2.0f * PI / rate;
    phase2 += f2 * 2.0f * PI / rate;
    const float env =
        std::min(1.0f, u * 60.0f) * std::exp(-5.5f * u) * (1.0f - u);
    const float wave = 0.65f * std::sin(phase1) + 0.35f * std::sin(phase2);
    pcm[i] = static_cast<short>(26000.0f * env * wave);
  }
  Sound sound = LoadSoundFromWave(Wave{count, rate, 16, 1, pcm.data()});
  if (sound.frameCount > 0) {
    SetSoundVolume(sound, volume);
  }
  return sound;
}

void set_sfx(Sfx id, float start_hz, float end_hz, float length, float volume,
             float decay = 3.5f) {
  g_sfx[static_cast<size_t>(id)] =
      make_tone(start_hz, end_hz, length, volume, decay);
}

bool load_recorded_sfx(Sfx id, const char *path, float volume) {
  if (!FileExists(path)) {
    return false;
  }
  Sound sound = LoadSound(path);
  if (sound.frameCount == 0) {
    return false;
  }
  SetSoundVolume(sound, volume);
  g_sfx[static_cast<size_t>(id)] = sound;
  return true;
}

} // namespace

void load() {
  if (g_ready) {
    return;
  }
  InitAudioDevice();
  g_ready = IsAudioDeviceReady();
  if (!g_ready) {
    return;
  }

  if (!load_recorded_sfx(Sfx::Click, "assets/sfx/ok1.mp3", 0.28f)) {
    set_sfx(Sfx::Click, 740.0f, 880.0f, 0.14f, 0.16f);
  }
  if (!load_recorded_sfx(Sfx::Shoot, "assets/sfx/graze01.mp3", 0.14f)) {
    g_sfx[static_cast<size_t>(Sfx::Shoot)] = make_magic_shoot(0.085f);
  }
  if (!load_recorded_sfx(Sfx::Sniper, "assets/sfx/sniper.wav", 0.35f)) {
    set_sfx(Sfx::Sniper, 1180.0f, 320.0f, 0.22f, 0.16f, 2.8f);
  }
  if (!load_recorded_sfx(Sfx::EnemyHit, "assets/sfx/graze04.mp3", 0.16f)) {
    set_sfx(Sfx::EnemyHit, 620.0f, 340.0f, 0.045f, 0.07f, 6.0f);
  }
  if (!load_recorded_sfx(Sfx::EnemyKill, "assets/sfx/explosion05.mp3", 0.28f)) {
    set_sfx(Sfx::EnemyKill, 320.0f, 90.0f, 0.12f, 0.14f, 3.8f);
  }
  if (!load_recorded_sfx(Sfx::PlayerHit, "assets/sfx/player_hit.wav", 0.36f)) {
    set_sfx(Sfx::PlayerHit, 175.0f, 40.0f, 0.35f, 0.32f);
  }
  if (!load_recorded_sfx(Sfx::WaveSpawn, "assets/sfx/boss_timer1.mp3", 0.25f)) {
    set_sfx(Sfx::WaveSpawn, 220.0f, 330.0f, 0.26f, 0.11f, 2.5f);
  }
  if (!load_recorded_sfx(Sfx::Upgrade, "assets/sfx/ok1.mp3", 0.35f)) {
    set_sfx(Sfx::Upgrade, 587.0f, 1175.0f, 0.28f, 0.16f);
  }
  if (!load_recorded_sfx(Sfx::Win, "assets/sfx/boss_timer2-1.mp3", 0.35f)) {
    set_sfx(Sfx::Win, 587.0f, 1175.0f, 0.80f, 0.18f);
  }
  if (!load_recorded_sfx(Sfx::Lose, "assets/sfx/explosion01.mp3", 0.40f)) {
    set_sfx(Sfx::Lose, 330.0f, 82.0f, 1.10f, 0.24f);
  }

  for (auto &note : g_notes) {
    note = make_tone(440.0f, 440.0f, 1.35f, 0.065f, 3.3f);
  }
}

void unload() {
  if (!g_ready) {
    return;
  }
  for (auto &s : g_sfx) {
    if (s.frameCount > 0) {
      UnloadSound(s);
    }
  }
  for (auto &n : g_notes) {
    if (n.frameCount > 0) {
      UnloadSound(n);
    }
  }
  CloseAudioDevice();
  g_ready = false;
}

void play(Sfx sfx) {
  if (!g_ready || g_muted) {
    return;
  }
  Sound &s = g_sfx[static_cast<size_t>(sfx)];
  if (s.frameCount == 0) {
    return;
  }
  // 高频触发的射击/受击/击杀音效加入轻微随机音高，避免连发机械单调
  if (sfx == Sfx::Shoot || sfx == Sfx::EnemyHit || sfx == Sfx::EnemyKill) {
    const float pitch = 0.92f + static_cast<float>(GetRandomValue(0, 16)) * 0.01f;
    SetSoundPitch(s, pitch);
  } else {
    SetSoundPitch(s, 1.0f);
  }
  PlaySound(s);
}

void update_bgm(float dt, bool in_battle, bool boss_wave) {
  if (!g_ready) {
    return;
  }
  if (g_muted) {
    for (auto &n : g_notes) {
      if (n.frameCount > 0 && IsSoundPlaying(n)) {
        StopSound(n);
      }
    }
    return;
  }

  g_until_beat -= dt;
  if (g_until_beat > 0.0f) {
    return;
  }
  g_until_beat += in_battle ? (boss_wave ? 0.14f : 0.18f) : 0.235f;

  constexpr int melody[] = {0,  7,  12, 0,  15, 14, 12, 7,  3,  10, 15,
                            0,  17, 15, 10, 0,  5,  12, 17, 19, 0,  17,
                            15, 12, 7,  14, 10, 0,  12, 10, 7,  0};
  constexpr int roots[] = {-12, -9, -7, -5, -12, -9, -5, -12};

  auto play_note = [](int slot, int semitone, float volume) {
    Sound &s = g_notes[static_cast<size_t>(slot)];
    if (s.frameCount == 0) {
      return;
    }
    SetSoundPitch(s, std::pow(2.0f, static_cast<float>(semitone - 7) / 12.0f));
    SetSoundVolume(s, volume);
    PlaySound(s);
  };

  if (g_beat % 8 == 0) {
    play_note(4 + (g_beat / 8) % 2, roots[(g_beat / 8) % 8], 0.10f);
  }
  const int semitone = melody[g_beat % 32];
  if (semitone != 0 || g_beat % 8 == 0) {
    const int bonus = ((g_beat / 32) % 2 != 0 && g_beat % 4 == 2) ? 7 : 0;
    play_note(g_beat % 4, semitone + bonus, (g_beat % 2 == 0) ? 0.075f : 0.05f);
  }
  g_beat = (g_beat + 1) % 64;
}

void toggle_mute() { g_muted = !g_muted; }

bool is_muted() { return g_muted; }

} // namespace game_audio
