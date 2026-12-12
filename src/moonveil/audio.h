#pragma once
#include "game.h"

namespace moon {
class Audio {
public:
    Audio();
    ~Audio();
    void update(Run &game, float dt, bool silent);
private:
    bool ready = false;
    int beat = 0;
    float untilBeat = 0;
    std::array<Sound, int(Cue::Count)> cues{};
    std::array<Sound, 6> notes{};
};
} // namespace moon
