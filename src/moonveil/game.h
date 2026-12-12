#pragma once

#include "raylib.h"
#include "raymath.h"
#include <array>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

namespace moon {

constexpr float fieldW = 936, fieldH = 736, coreRadius = 3, grazeRadius = 25;
constexpr int lastWave = 8, slotCount = 6, maxRank = 3;
constexpr Vector2 center{fieldW / 2, fieldH / 2};

enum class Screen { Title, Guide, Battle, Pause, Blessing, Shop, Victory, Death };
enum class Foe { Moth, Archer, Charger, Bloom, Guard, Queen };
enum class Art { Seal, Comet, Fan, Frost, Chain, Orbit, Heart, Power, Haste, Magnet, Crit, Step, Pulse, Luck, Heal,
                 Counter, Still, Eclipse };
enum class Fx { Spark, Ring, Arc, Graze, Strike, Clear, Collect };
enum class Cue { Tap, Fire, Kill, Pickup, Graze, Hit, Burst, Phase, Win, Lose, Count };

struct Info {
    const char *name, *detail;
    int cost;
    Color color;
};

const Info &info(Art art);
bool isWeapon(Art art);
const char *waveName(int wave);
const char *phaseName(int wave, int phase);
Vector2 polar(float angle, float radius = 1);

struct Input {
    Vector2 dir{};
    bool focus = false, burst = false;
};

struct FoeState {
    Foe kind;
    Vector2 pos;
    float hp, maximum, radius, speed;
    int id;
    float birth = .65f, age = 0, fire = 1, flash = 0, chill = 0;
    float dash = 0, shield = 0;
    Vector2 aim{};
    int volley = 0, phase = 0;
    bool boss() const { return kind == Foe::Guard || kind == Foe::Queen; }
};

struct Bullet {
    Vector2 pos, vel;
    float radius, curve;
    int style;
    bool grazed = false;
    float age = 0;
};

struct Shot {
    Vector2 pos, vel;
    Art kind;
    float damage, life;
    int rank;
    std::vector<int> pierced{};
};

struct Weapon {
    Art art;
    int rank = 1;
    float wait = 0;
};

struct Effect {
    Fx type;
    Vector2 pos, end;
    float duration, time, size;
    Color color;
    int value;
};

struct Offer {
    Art art;
    int price;
    bool locked = false, sold = false;
};

struct Player {
    Vector2 pos = center, move{};
    int hp = 6, maxHP = 6, coins = 0;
    float energy = 100, immunity = 0, hurt = 0, cast = 0;
    float power = 1, haste = 1, speed = 250, crit = .05f, magnet = 122;
    float charge = 1;
    int fortune = 0;
    bool focused = false;
    std::vector<Weapon> weapons;
    std::optional<Art> treasure;
    int burstCost() const { return treasure == Art::Eclipse ? 65 : 100; }
    int rank(Art art) const;
};

struct Run {
    Screen screen = Screen::Title;
    Player player;
    int hero = 0, difficulty = 1;
    int wave = 0, kills = 0, grazes = 0, score = 0;
    int waveKills = 0, waveGrazes = 0, earnings = 0;
    float elapsed = 0, duration = 0, banner = 0;
    std::vector<FoeState> foes;
    std::vector<Bullet> bullets;
    std::vector<Shot> shots;
    std::vector<Vector2> gems;
    std::vector<Effect> effects;
    std::array<bool, static_cast<int>(Cue::Count)> cues{};
    std::array<Art, 3> blessings{};
    std::array<Offer, 4> offers{};
    int rerolls = 0;

    void start(int character, int mode, uint32_t seed);
    void tick(float dt, Input input);
    void pause();
    void choose(int index);
    bool buy(int index);
    void lock(int index);
    bool reroll();
    void depart();
    int rerollPrice() const { return 4 + rerolls * 3; }
    int remaining() const;
    bool bossWave() const { return wave == 4 || wave == lastWave; }
    const FoeState *boss() const;
    void sound(Cue cue) { cues[static_cast<int>(cue)] = true; }
    Vector2 satellite(int slot) const;

private:
    std::mt19937 rng;
    float spawnTimer = 0;
    int nextId = 0, batch = 0;

    float random(float lo, float hi);
    void beginWave();
    void finishWave();
    void stock();
    void apply(Art art);
    void spawn(Foe kind, Vector2 pos);
    void swarm();
    void enemyStep(FoeState &foe, float dt);
    void spell(FoeState &foe);
    void shoot(Vector2 pos, float angle, float speed, int style, float radius = 5, float curve = 0);
    FoeState *nearest(Vector2 from, float range, const std::vector<int> &ignore = {});
    void attack(float dt);
    void projectiles(float dt);
    void hurt();
    void hit(FoeState &foe, float amount);
    void burst();
    void collect(float dt);
    void effect(Fx fx, Vector2 pos, float lifetime, float size, Color color, Vector2 end = {}, int value = 0);
};

} // namespace moon
