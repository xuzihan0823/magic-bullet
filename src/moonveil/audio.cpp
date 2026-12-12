#include "audio.h"
#include <cmath>

namespace moon {
namespace {
Sound tone(float start, float end, float seconds, float volume, float decay) {
    constexpr unsigned rate = 24000;
    unsigned count = unsigned(seconds * rate);
    std::vector<short> pcm(count);
    float phase = 0;
    for (unsigned i = 0; i < count; ++i) {
        float u = float(i) / count;
        phase += (start + (end - start) * u) * 2 * PI / rate;
        float envelope = std::min(1.f, u * 45) * std::exp(-decay * u) * (1 - u);
        float wave = .75f * std::sin(phase) + .17f * std::sin(phase * 2.003f) + .08f * std::sin(phase * 3);
        pcm[i] = short(32000 * envelope * wave);
    }
    auto sound = LoadSoundFromWave(Wave{count, rate, 16, 1, pcm.data()});
    if (sound.frameCount) SetSoundVolume(sound, volume);
    return sound;
}
}

Audio::Audio() {
    InitAudioDevice();
    ready = IsAudioDeviceReady();
    if (!ready) return;
    auto set = [&](Cue cue, float start, float end, float length, float volume) {
        cues[int(cue)] = tone(start, end, length, volume, 3.5f);
    };
    set(Cue::Tap, 740, 880, .14f, .16f);
    set(Cue::Fire, 730, 245, .075f, .048f);
    set(Cue::Kill, 240, 54, .105f, .10f);
    set(Cue::Pickup, 1108, 1479, .15f, .09f);
    set(Cue::Graze, 1480, 1850, .17f, .11f);
    set(Cue::Hit, 175, 40, .37f, .36f);
    set(Cue::Burst, 100, 880, .76f, .24f);
    set(Cue::Phase, 294, 440, .62f, .19f);
    set(Cue::Win, 587, 1175, .8f, .15f);
    set(Cue::Lose, 330, 82, 1.2f, .24f);
    for (auto &note : notes) note = tone(440, 440, 1.35f, .067f, 3.3f);
}

Audio::~Audio() {
    if (!ready) return;
    for (auto s : cues) if (s.frameCount) UnloadSound(s);
    for (auto s : notes) if (s.frameCount) UnloadSound(s);
    CloseAudioDevice();
}

void Audio::update(Run &game, float dt, bool silent) {
    if (!ready) return;
    if (silent) {
        for (auto note : notes) if (note.frameCount && IsSoundPlaying(note)) StopSound(note);
        for (auto s : cues) if (s.frameCount && IsSoundPlaying(s)) StopSound(s);
        game.cues.fill(false);
        return;
    }
    for (int i = 0; i < int(cues.size()); ++i)
        if (game.cues[i] && cues[i].frameCount) PlaySound(cues[i]);
    game.cues.fill(false);
    untilBeat -= dt;
    if (untilBeat > 0) return;
    const bool playing = game.screen == Screen::Battle;
    untilBeat += playing ? (game.bossWave() ? .14f : .18f) : .235f;
    constexpr int melody[] = {0,7,12,0,15,14,12,7, 3,10,15,0,17,15,10,0,
                              5,12,17,19,0,17,15,12, 7,14,10,0,12,10,7,0};
    constexpr int roots[] = {-12, -9, -7, -5, -12, -9, -5, -12};
    auto play = [&](int slot, int semitone, float volume) {
        Sound s = notes[slot];
        if (!s.frameCount) return;
        SetSoundPitch(s, std::pow(2.f, (semitone - 7) / 12.f));
        SetSoundVolume(s, volume);
        PlaySound(s);
    };
    if (beat % 8 == 0) play(4 + beat / 8 % 2, roots[beat / 8 % 8], .11f);
    int semitone = melody[beat % 32];
    if (semitone || beat % 8 == 0)
        play(beat % 4, semitone + ((beat / 32) % 2 && beat % 4 == 2 ? 7 : 0), beat % 2 == 0 ? .078f : .05f);
    beat = (beat + 1) % 64;
}
} // namespace moon
