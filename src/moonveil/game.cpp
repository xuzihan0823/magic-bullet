#include "game.h"
#include <algorithm>
#include <cmath>

namespace moon {

namespace {
constexpr Color mint{111, 244, 219, 255}, lilac{192, 166, 255, 255}, rose{255, 125, 151, 255};
constexpr Color sun{255, 211, 122, 255}, sky{122, 207, 255, 255};
constexpr Info catalog[] = {
    {"追月符", "自动追踪最近的敌人", 23, mint},
    {"贯星梭", "贯穿整排敌人", 25, sky},
    {"千羽扇", "扇形齐射，低速时收束", 27, lilac},
    {"霜华珠", "爆裂并减速周围敌人", 28, sky},
    {"鸣雷铃", "闪电在敌人之间跳跃", 29, sun},
    {"两仪玉", "环绕自身，持续伤敌", 22, rose},
    {"长生结", "生命上限 +1，回复 2 点", 23, rose},
    {"赤焰印", "所有法器伤害 +22%", 21, rose},
    {"急雨", "所有法器攻速 +20%", 21, mint},
    {"引灵", "吸取范围 +90，获得 8 灵晶", 16, sky},
    {"会心", "双倍伤害概率 +12%", 17, sun},
    {"风行", "移动速度 +32，回复 1 点", 16, mint},
    {"回响", "灵力获取 +40%，灵力 +50", 17, lilac},
    {"丰收", "每波额外结算 7 灵晶", 12, sun},
    {"甘露", "立即回复 3 点生命", 12, rose},
    {"返星镜", "每次擦弹射出两枚追踪符", 0, sun},
    {"凝时钟", "低速移动时，敌弹减速 35%", 0, sky},
    {"月蚀印", "释放符卡只需 65 灵力", 0, rose},
};

constexpr float tau = 2 * PI;
bool near(Vector2 a, Vector2 b, float distance) {
    return Vector2DistanceSqr(a, b) <= distance * distance;
}
bool outside(Vector2 p) {
    return p.x < -35 || p.x > fieldW + 35 || p.y < -35 || p.y > fieldH + 35;
}
Vector2 clampField(Vector2 p, float pad) {
    return {std::clamp(p.x, pad, fieldW - pad), std::clamp(p.y, pad, fieldH - pad)};
}
float angleOf(Vector2 delta) { return std::atan2(delta.y, delta.x); }
}

const Info &info(Art art) { return catalog[static_cast<int>(art)]; }
bool isWeapon(Art art) { return art <= Art::Orbit; }
Vector2 polar(float angle, float r) { return {r * std::cos(angle), r * std::sin(angle)}; }

const char *waveName(int wave) {
    constexpr const char *names[] = {"", "暮色参道", "灯影石阶", "夜樱乱舞", "镜湖守卫",
                                     "风过竹林", "萤火回廊", "星落神社", "月隐之主"};
    return names[wave];
}

const char *phaseName(int wave, int phase) {
    constexpr const char *names[] = {"双轮映水", "千羽破镜", "流萤织夜", "彼岸花开", "满月终曲"};
    return names[phase + (wave == lastWave ? 2 : 0)];
}

int Player::rank(Art art) const {
    for (const auto &w : weapons) if (w.art == art) return w.rank;
    return 0;
}

float Run::random(float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(rng);
}

const FoeState *Run::boss() const {
    for (const auto &enemy : foes) if (enemy.boss()) return &enemy;
    return nullptr;
}

int Run::remaining() const { return std::max(0, int(std::ceil(duration - elapsed))); }

void Run::start(int character, int mode, uint32_t seed) {
    *this = Run{};
    rng.seed(seed);
    hero = character;
    difficulty = mode;
    player.coins = 8;
    player.weapons.push_back({hero == 0 ? Art::Seal : Art::Comet});
    if (hero == 0) player.charge = 1.35f;
    else {
        player.maxHP = player.hp = 5;
        player.crit = .23f;
    }
    if (difficulty == 0) {
        player.maxHP += 2;
        player.hp = player.maxHP;
        player.energy = 200;
    }
    beginWave();
}

void Run::beginWave() {
    screen = Screen::Battle;
    ++wave;
    waveKills = waveGrazes = batch = 0;
    elapsed = spawnTimer = 0;
    duration = bossWave() ? 0 : 20 + 2 * wave;
    banner = 1.8f;
    player.pos = {center.x, bossWave() ? 555.f : 400.f};
    player.immunity = 1.4f;
    player.cast = player.hurt = 0;
    player.focused = false;
    player.move = {};
    for (auto &weapon : player.weapons) weapon.wait = 0;
    if (bossWave()) spawn(wave == 4 ? Foe::Guard : Foe::Queen, {center.x, 97});
    else swarm();
    sound(Cue::Phase);
}

void Run::pause() {
    if (screen == Screen::Battle) screen = Screen::Pause;
    else if (screen == Screen::Pause) screen = Screen::Battle;
}

void Run::finishWave() {
    score += wave * 500 + 30 * player.hp;
    if (wave == lastWave) {
        screen = Screen::Victory;
        sound(Cue::Win);
        return;
    }
    earnings = 10 + wave + int(gems.size()) / 2 + player.fortune;
    player.coins += earnings;
    player.hp = std::min(player.hp + (difficulty == 0 ? 3 : 1), player.maxHP);
    player.energy = std::min(200.f, player.energy + 25);
    foes.clear();
    shots.clear();
    gems.clear();
    bullets.clear();
    effects.clear();
    screen = Screen::Blessing;
    sound(Cue::Win);
    if (wave == 4) {
        blessings = {Art::Counter, Art::Still, Art::Eclipse};
        return;
    }
    std::vector<Art> pool{Art::Heart, Art::Power, Art::Haste, Art::Magnet, Art::Pulse};
    if (player.speed < 340) pool.push_back(Art::Step);
    if (player.crit < .95f) pool.push_back(Art::Crit);
    if (wave < lastWave - 1) pool.push_back(Art::Luck);
    std::shuffle(pool.begin(), pool.end(), rng);
    std::copy_n(pool.begin(), 3, blessings.begin());
}

void Run::apply(Art art) {
    for (auto &w : player.weapons) {
        if (w.art == art) {
            ++w.rank;
            return;
        }
    }
    auto heal = [&](int count) { player.hp = std::min(player.maxHP, player.hp + count); };
    switch (art) {
        case Art::Heart: ++player.maxHP; heal(2); break;
        case Art::Power: player.power += .22f; break;
        case Art::Haste: player.haste += .2f; break;
        case Art::Magnet: player.magnet += 90; player.coins += 8; break;
        case Art::Crit: player.crit = std::min(1.f, player.crit + .12f); break;
        case Art::Step: player.speed += 32; heal(1); break;
        case Art::Pulse: player.charge += .4f; player.energy = std::min(200.f, player.energy + 50); break;
        case Art::Luck: player.fortune += 7; break;
        case Art::Heal: heal(3); break;
        case Art::Counter:
        case Art::Still:
        case Art::Eclipse: player.treasure = art; break;
        default: player.weapons.push_back({art}); break;
    }
}

void Run::choose(int i) {
    if (screen != Screen::Blessing || i < 0 || i >= 3) return;
    apply(blessings[i]);
    screen = Screen::Shop;
    rerolls = 0;
    stock();
    sound(Cue::Tap);
}

void Run::stock() {
    std::vector<Art> pool;
    for (int i = 0; i < slotCount; ++i) {
        auto art = static_cast<Art>(i);
        if (player.rank(art) < maxRank) pool.push_back(art);
    }
    std::shuffle(pool.begin(), pool.end(), rng);
    std::vector<Art> charms{Art::Power, Art::Haste, Art::Heart, Art::Pulse, Art::Magnet};
    if (player.crit < .95f) charms.push_back(Art::Crit);
    if (player.speed < 340) charms.push_back(Art::Step);
    if (wave < lastWave - 1) charms.push_back(Art::Luck);
    if (player.hp < player.maxHP) charms.push_back(Art::Heal);
    std::shuffle(charms.begin(), charms.end(), rng);
    for (const auto &offer : offers) {
        if (!offer.locked) continue;
        std::erase(pool, offer.art);
        std::erase(charms, offer.art);
    }
    for (int i = 0; i < 4; ++i) {
        if (offers[i].locked) continue;
        auto &bag = i < 2 && !pool.empty() ? pool : charms;
        const auto art = bag.back();
        bag.pop_back();
        offers[i] = {art, info(art).cost + wave + player.rank(art) * 5};
    }
}

bool Run::buy(int i) {
    if (screen != Screen::Shop || i < 0 || i >= 4) return false;
    auto &offer = offers[i];
    if (offer.sold || offer.price > player.coins || player.rank(offer.art) == maxRank ||
        (offer.art == Art::Heal && player.hp == player.maxHP)) return false;
    player.coins -= offer.price;
    apply(offer.art);
    offer.sold = true;
    offer.locked = false;
    sound(Cue::Pickup);
    return true;
}

void Run::lock(int i) {
    if (screen == Screen::Shop && i >= 0 && i < 4 && !offers[i].sold) {
        offers[i].locked = !offers[i].locked;
        sound(Cue::Tap);
    }
}

bool Run::reroll() {
    if (screen != Screen::Shop || player.coins < rerollPrice() ||
        std::all_of(offers.begin(), offers.end(), [](const Offer &o) { return o.locked; })) return false;
    player.coins -= rerollPrice();
    ++rerolls;
    stock();
    sound(Cue::Tap);
    return true;
}

void Run::depart() {
    if (screen == Screen::Shop) beginWave();
}

void Run::spawn(Foe kind, Vector2 pos) {
    const float scale = 1 + (wave - 1) * .26f + std::max(0, wave - 3) * .72f;
    float hp = 9 * scale, radius = 15, speed = 90 + 9 * wave;
    switch (kind) {
        case Foe::Moth: break;
        case Foe::Archer: hp = 14 * scale; speed = 72; break;
        case Foe::Charger: hp = 20 * scale; speed = 92; radius = 17; break;
        case Foe::Bloom: hp = 23 * scale; speed = 51; radius = 18; break;
        case Foe::Guard: hp = 2750; radius = 32; speed = 0; break;
        case Foe::Queen: hp = 14800; radius = 38; speed = 0; break;
    }
    hp *= difficulty == 0 ? .7f : difficulty == 2 ? 1.48f : 1.f;
    FoeState foe{kind, pos, hp, hp, radius, speed, ++nextId};
    foe.fire = foe.boss() ? .7f : random(.15f, .7f);
    foes.push_back(foe);
}

void Run::swarm() {
    const int count = batch == 0 ? 5 : 2 + (wave >= 3) + (wave >= 6) + (batch % 3 == 0);
    for (int i = 0; i < count && foes.size() < 42; ++i) {
        Vector2 p;
        for (int attempt = 0; attempt < 20; ++attempt) {
            p = {random(44, fieldW - 44), random(44, fieldH - 44)};
            if (!near(p, player.pos, 240) &&
                std::none_of(foes.begin(), foes.end(), [&](const auto &f) { return near(p, f.pos, 66); })) break;
        }
        if (near(p, player.pos, 210)) continue;
        const float type = random(0, 1);
        Foe kind = type < .56f ? Foe::Moth : Foe::Archer;
        if (wave >= 2 && type < .2f) kind = Foe::Charger;
        if (wave >= 3 && type > .84f) kind = Foe::Bloom;
        if (batch == 0 && i == 0) kind = Foe::Archer;
        spawn(kind, p);
    }
    ++batch;
    spawnTimer = (1.87f - wave * .095f) * (difficulty == 2 ? .82f : difficulty == 0 ? 1.1f : 1.f);
}

void Run::shoot(Vector2 pos, float angle, float speed, int style, float radius, float curve) {
    const float scalar = difficulty == 0 ? .8f : difficulty == 2 ? 1.18f : 1.f;
    if (bossWave()) pos += polar(angle, 43);
    bullets.push_back({pos, polar(angle, speed * scalar), radius, curve, style});
}

void Run::spell(FoeState &f) {
    const float aim = angleOf(player.pos - f.pos);
    const int k = f.volley++;
    const bool final = f.kind == Foe::Queen;
    const int pattern = f.phase + (final ? 2 : 0);
    auto ring = [&](int n, float angle, float speed, int style, float curve = 0.f) {
        for (int j = 0; j < n; ++j) shoot(f.pos, angle + j * tau / n, speed, style, 5, curve);
    };
    switch (pattern) {
        case 0:
            ring(12, k * .23f, 138, 0);
            ring(12, -k * .23f + .14f, 102, 1);
            f.fire = .78f;
            break;
        case 1:
            for (int j = -3; j <= 3; ++j) shoot(f.pos, aim + j * .21f, 186, 2, 5);
            if (k % 2 == 0) ring(18, .19f * k, 118, 1, .13f);
            f.fire = k % 4 == 3 ? 1.05f : .45f;
            break;
        case 2:
            ring(7, k * .17f, 132, k % 2, 0.08f);
            if (k % 6 == 0) {
                for (int i = -2; i <= 2; ++i) shoot(f.pos, aim + i * .22f, 205, 2, 6);
            }
            f.fire = .19f;
            break;
        case 3:
            for (int j = 0; j < 40; ++j) {
                float a = j * tau / 40 + k * .32f;
                shoot(f.pos, a, 143 + 49 * std::cos(5 * (a - k * .32f)), j % 2, 5, k % 2 ? .19f : -.19f);
            }
            f.fire = .84f;
            break;
        default:
            ring(8, k * .18f, 163, 0);
            ring(8, -k * .18f, 120, 1);
            if (k % 5 == 0) ring(14, aim, 209, 2);
            f.fire = k % 10 == 9 ? .86f : .275f;
    }
}

void Run::enemyStep(FoeState &f, float dt) {
    f.flash = std::max(0.f, f.flash - dt);
    f.chill = std::max(0.f, f.chill - dt);
    f.shield = std::max(0.f, f.shield - dt);
    if (f.birth > 0) {
        f.birth -= dt;
        if (f.birth <= 0 && near(player.pos, f.pos, f.radius + 40)) f.birth = .2f;
        return;
    }
    f.age += dt;
    f.fire -= dt;
    const auto delta = player.pos - f.pos;
    const auto dir = Vector2Normalize(delta);
    const float distance = Vector2Length(delta);
    float step = f.speed * dt * (f.chill > 0 ? .46f : 1.f);
    if (f.boss()) {
        f.pos = {center.x + std::sin(.73f * f.age) * 222, 162 - 65 * std::cos(f.age * .9f)};
        if (f.fire <= 0 && f.shield <= 0) spell(f);
    } else if (f.kind == Foe::Charger) {
        if (f.dash > 0) {
            if (f.dash < .44f) f.pos += f.aim * (dt * 530);
            f.dash -= dt;
        } else if (distance < 270 && f.fire <= 0) {
            f.dash = .98f;
            f.aim = dir;
            f.fire = 2.25f;
        } else if (f.fire < 1) f.pos += dir * step;
    } else if (f.kind == Foe::Moth) {
        f.pos += Vector2Rotate(dir, std::sin(f.age * 3 + f.id) * .38f) * step;
        if (wave >= 5 && f.id % 3 != 0 && f.fire <= 0) {
            shoot(f.pos, angleOf(delta), 175, 2);
            f.fire = 3.4f;
        }
    } else {
        const float radial = std::clamp((distance - 280) / 62, -.85f, 1.f);
        f.pos += (dir * radial + Vector2{-dir.y, dir.x} * (f.id % 2 ? .56f : -.56f)) * step;
        if (f.fire <= 0) {
            if (f.kind == Foe::Archer) {
                int wings = wave >= 6 ? 2 : 1;
                for (int i = -wings; i <= wings; ++i)
                    shoot(f.pos, angleOf(delta) + i * .23f, 142 + 6 * wave, 0);
                f.fire = 2.42f - wave * .09f;
            } else {
                for (int i = 0; i < 12; ++i) shoot(f.pos, tau * i / 12 + f.age, 116, 1, 5, .12f);
                f.fire = 3.1f;
            }
        }
    }
    f.pos = clampField(f.pos, f.radius);
    if (near(player.pos, f.pos, f.radius + coreRadius)) hurt();
}

void Run::effect(Fx fx, Vector2 pos, float lifetime, float size, Color color, Vector2 end, int value) {
    effects.push_back({fx, pos, end, lifetime, lifetime, size, color, value});
}

FoeState *Run::nearest(Vector2 from, float range, const std::vector<int> &ignore) {
    FoeState *target = nullptr;
    float best = range * range;
    for (auto &f : foes) {
        if (f.birth > 0 || f.hp <= 0 || f.shield > 0 ||
            std::find(ignore.begin(), ignore.end(), f.id) != ignore.end()) continue;
        float d = Vector2DistanceSqr(f.pos, from);
        if (d < best) {
            best = d;
            target = &f;
        }
    }
    return target;
}

void Run::hit(FoeState &f, float damage) {
    if (f.hp <= 0 || f.birth > 0 || f.shield > 0) return;
    const bool crit = random(0, 1) < player.crit;
    const float total = damage * player.power * (crit ? 2 : 1);
    f.hp -= total;
    f.flash = .08f;
    effect(Fx::Strike, f.pos + Vector2{random(-12, 12), -f.radius}, .39f,
           crit ? 22 : 16, crit ? sun : mint, {}, int(std::round(total)));
    if (f.boss()) {
        const int phases = f.kind == Foe::Guard ? 2 : 3;
        const float cutoff = f.maximum * (phases - f.phase - 1) / phases;
        if (cutoff > 0 && f.hp <= cutoff) {
            f.hp = cutoff;
            ++f.phase;
            f.shield = 1.35f;
            f.volley = 0;
            f.fire = 1.55f;
            bullets.clear();
            banner = 1.35f;
            player.energy = std::min(200.f, player.energy + 25);
            effect(Fx::Ring, f.pos, .9f, 460, lilac);
            sound(Cue::Phase);
        }
    }
    if (f.hp > 0) return;
    ++kills;
    ++waveKills;
    score += f.boss() ? 2000 : 50;
    player.energy = std::min(200.f, player.energy + player.charge * .82f);
    if (f.boss()) bullets.clear();
    const int count = f.boss() ? 25 : (f.kind == Foe::Bloom ? 2 : 1);
    for (int i = 0; i < count; ++i)
        gems.push_back(clampField(f.pos + polar(i * 2.4f, count > 2 ? i * 2.5f : i * 17.f), 8));
    effect(Fx::Spark, f.pos, .45f, f.boss() ? 130 : 38, sun);
    sound(Cue::Kill);
}

Vector2 Run::satellite(int slot) const {
    return player.pos + polar(elapsed * 1.45f + slot * tau / int(player.weapons.size()), 40);
}

void Run::attack(float dt) {
    for (int slot = 0; slot < int(player.weapons.size()); ++slot) {
        auto &w = player.weapons[slot];
        w.wait -= dt * player.haste;
        if (w.wait > 0) continue;
        const int r = w.rank;
        if (w.art == Art::Orbit) {
            for (int i = 0; i <= r; ++i) {
                Vector2 orb = player.pos + polar(elapsed * 3 + i * tau / (r + 1), 76);
                for (auto &f : foes) if (near(orb, f.pos, f.radius + 18)) hit(f, 10 + 6 * r);
            }
            w.wait = .12f;
            continue;
        }
        FoeState *target = nearest(player.pos, bossWave() ? 1250 : 530);
        if (!target) continue;
        const Vector2 origin = satellite(slot);
        const auto dir = Vector2Normalize(target->pos - origin);
        auto fire = [&](float speed, float angle, float damage) {
            shots.push_back({origin, Vector2Rotate(dir, angle) * speed, w.art, damage, 2.1f, r});
        };
        switch (w.art) {
            case Art::Seal:
                fire(560, 0, 5 + 3 * r);
                w.wait = .255f - .035f * r;
                break;
            case Art::Comet:
                fire(880, 0, 9 + 6 * r);
                w.wait = .46f - .05f * r;
                break;
            case Art::Fan:
                for (int j = -r - 1; j <= r + 1; ++j)
                    fire(545, j * (player.focused ? .055f : .16f), 5 + 2 * r);
                w.wait = .58f;
                break;
            case Art::Frost:
                fire(448, 0, 12 + 9 * r);
                w.wait = .85f;
                break;
            case Art::Chain: {
                std::vector<int> used;
                Vector2 from = origin;
                for (int j = 0; target && j < r + 2; ++j) {
                    effect(Fx::Arc, from, .14f, 3, sun, target->pos);
                    hit(*target, 8 + 7 * r);
                    from = target->pos;
                    used.push_back(target->id);
                    target = nearest(from, 240, used);
                }
                w.wait = .69f;
                break;
            }
            default: break;
        }
        if (slot == 0) sound(Cue::Fire);
    }
}

void Run::hurt() {
    if (player.immunity > 0 || player.hp <= 0) return;
    --player.hp;
    player.immunity = 1.65f;
    player.hurt = .38f;
    sound(Cue::Hit);
    effect(Fx::Ring, player.pos, .42f, 104, rose);
}

void Run::burst() {
    if (player.energy < player.burstCost() || player.cast > 0) return;
    player.energy -= player.burstCost();
    player.cast = .95f;
    player.immunity = 1.9f;
    score += int(bullets.size()) * 5;
    for (const auto &b : bullets) effect(Fx::Clear, b.pos, .38f, 18, mint);
    bullets.clear();
    for (auto &f : foes) hit(f, f.boss() ? 125 : 60);
    effect(Fx::Ring, player.pos, .95f, 950, mint);
    sound(Cue::Burst);
}

void Run::projectiles(float dt) {
    for (auto &s : shots) {
        if (s.kind == Art::Seal || s.kind == Art::Frost) {
            if (auto *target = nearest(s.pos, 1000)) {
                Vector2 desired = Vector2Normalize(target->pos - s.pos) * Vector2Length(s.vel);
                s.vel = Vector2Lerp(s.vel, desired, std::min(1.f, dt * 16));
            }
        }
        s.pos += s.vel * dt;
        s.life -= dt;
        for (auto &f : foes) {
            if (f.hp <= 0 || f.birth > 0 || !near(f.pos, s.pos, f.radius + 7)) continue;
            if (s.kind == Art::Comet) {
                if (std::find(s.pierced.begin(), s.pierced.end(), f.id) != s.pierced.end()) continue;
                hit(f, s.damage);
                s.pierced.push_back(f.id);
            } else {
                if (s.kind == Art::Frost) {
                    const float radius = 70 + 22 * s.rank;
                    effect(Fx::Ring, s.pos, .33f, radius, sky);
                    for (auto &other : foes) {
                        if (near(s.pos, other.pos, radius)) {
                            hit(other, s.damage);
                            other.chill = 1.35f;
                        }
                    }
                } else hit(f, s.damage);
                s.life = 0;
                break;
            }
        }
    }
    std::erase_if(shots, [](auto &s) { return s.life <= 0 || outside(s.pos); });
    float bulletTime = dt * (player.treasure == Art::Still && player.focused ? .65f : 1.f);
    for (auto &b : bullets) {
        if (b.curve != 0) b.vel = Vector2Rotate(b.vel, b.curve * bulletTime);
        b.pos += b.vel * bulletTime;
        b.age += bulletTime;
        if (player.immunity > 0) continue;
        if (near(b.pos, player.pos, b.radius + coreRadius)) {
            hurt();
        } else if (!b.grazed && near(b.pos, player.pos, grazeRadius + b.radius)) {
            b.grazed = true;
            ++grazes;
            ++waveGrazes;
            score += 35;
            if (grazes % 3 == 0) ++player.coins;
            player.energy = std::min(200.f, player.energy + player.charge * 6);
            if (player.treasure == Art::Counter) {
                for (float side : {-1.f, 1.f})
                    shots.push_back({player.pos, {side * 345, -420}, Art::Seal, 27, 2.1f, 1});
            }
            sound(Cue::Graze);
            effect(Fx::Graze, player.pos + Vector2{0, -28}, .41f, 17, sun);
        }
    }
    std::erase_if(bullets, [&](const Bullet &b) {
        return outside(b.pos) || b.age > 10 || (player.hurt > .32f && near(b.pos, player.pos, 86));
    });
}

void Run::collect(float dt) {
    std::erase_if(gems, [&](Vector2 &gem) {
        if (!near(gem, player.pos, player.magnet) && player.cast <= 0) return false;
        gem += Vector2Normalize(player.pos - gem) * (650 * dt);
        if (!near(gem, player.pos, 17)) return false;
        ++player.coins;
        score += 10;
        effect(Fx::Collect, gem, .22f, 23, mint);
        sound(Cue::Pickup);
        return true;
    });
}

void Run::tick(float dt, Input input) {
    if (screen != Screen::Battle) return;
    elapsed += dt;
    auto decay = [dt](float &timer) { timer = std::max(0.f, timer - dt); };
    decay(player.hurt);
    decay(player.cast);
    decay(player.immunity);
    decay(banner);
    for (auto &fx : effects) fx.time -= dt;
    std::erase_if(effects, [](const Effect &fx) { return fx.time <= 0; });
    player.focused = input.focus;
    player.move = Vector2Normalize(input.dir);
    player.pos = clampField(player.pos + player.move * (player.speed * (input.focus ? .41f : 1.f) * dt), 14);
    if (input.burst) burst();
    if (!bossWave()) {
        spawnTimer -= dt;
        if (spawnTimer <= 0 && duration - elapsed > 1.2f) swarm();
    }
    for (auto &f : foes) if (f.hp > 0) enemyStep(f, dt);
    attack(dt);
    projectiles(dt);
    collect(dt);
    std::erase_if(foes, [](const auto &f) { return f.hp <= 0; });
    if (player.hp <= 0) {
        screen = Screen::Death;
        sound(Cue::Lose);
    } else if (bossWave() ? !boss() : elapsed >= duration) finishWave();
}

} // namespace moon
