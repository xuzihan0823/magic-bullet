#include "game.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace moon;

namespace {
constexpr float dt = 1.f / 120;
void check(bool ok, const char *what) {
    if (!ok) {
        std::fprintf(stderr, "Failed: %s\n", what);
        std::exit(1);
    }
}

void movementAndGraze() {
    Run g;
    g.start(0, 1, 7);
    g.foes.clear();
    auto &p = g.player;
    Vector2 start = p.pos;
    g.tick(dt, {{1, 1}, true});
    check(std::abs(Vector2Distance(start, p.pos) - p.speed * .41f * dt) < .001f, "focus and diagonal speed");
    g.pause();
    auto here = p.pos;
    g.tick(dt, {{1, 0}, false, true});
    check(p.pos == here && p.energy == 100, "pause freezes battle");
    g.pause();
    p.immunity = 0;
    p.treasure = Art::Counter;
    int coins = p.coins;
    g.bullets.assign(3, {here + Vector2{18, 0}, {}, 5, 0, 0});
    g.tick(dt, {});
    check(g.grazes == 3 && p.coins == coins + 1 && g.shots.size() == 6, "graze returns seals and coins");
    g.tick(dt, {});
    check(g.grazes == 3 && p.hp == p.maxHP, "one reward per projectile");
    p.treasure = Art::Still;
    g.bullets = {{here + Vector2{100, 0}, {120, 0}, 5, 0, 0}};
    g.tick(dt, {{}, true});
    check(std::abs(g.bullets.front().pos.x - here.x - 100.65f) < .001f, "focused slow");
    p.treasure = Art::Eclipse;
    p.energy = 65;
    g.tick(dt, {{}, false, true});
    check(g.bullets.empty() && p.energy == 0 && p.immunity > 1, "spell cost and bullet cancel");
    p.immunity = 0;
    g.bullets.assign(4, {here, {}, 5, 0, 0});
    g.tick(dt, {});
    check(p.hp == p.maxHP - 1 && g.bullets.empty(), "no simultaneous multi-hit");
    p.immunity = p.hurt = 0;
    p.hp = 1;
    g.bullets = {{here, {}, 5, 0, 0}};
    g.tick(dt, {});
    check(g.screen == Screen::Death, "death");
    g.start(1, 1, 7);
    check(!p.treasure && p.hp == 5 && g.grazes == 0 && p.rank(Art::Comet) == 1 && g.wave == 1, "new run resets");
}

void shop() {
    Run g;
    g.start(0, 1, 2);
    g.elapsed = g.duration;
    g.tick(dt, {});
    check(g.screen == Screen::Blessing && g.bullets.empty(), "survival to blessing");
    g.choose(0);
    int coins = g.player.coins;
    g.choose(1);
    check(g.screen == Screen::Shop && coins == g.player.coins, "one blessing");
    g.lock(0);
    auto before = g.offers[0];
    check(g.reroll() && g.player.coins == coins - 4 && g.rerollPrice() == 7, "reroll cost");
    check(g.offers[0].art == before.art && g.offers[0].locked, "lock on reroll");
    g.depart();
    g.elapsed = g.duration;
    g.tick(dt, {});
    g.choose(2);
    check(g.offers[0].locked && g.offers[0].art == before.art && g.offers[0].price == before.price,
          "persistent offer and price");
    g.player.coins = 0;
    check(!g.buy(0) && !g.reroll(), "insufficient coins");
    g.player.coins = 100;
    int rank = g.player.rank(before.art);
    check(g.buy(0) && !g.buy(0) && !g.offers[0].locked, "purchase exactly once");
    check(g.player.rank(before.art) == rank + 1, "weapon or rank");
    g.offers[0] = {Art::Seal, 1};
    g.player.weapons[0].rank = 2;
    check(g.buy(0) && g.player.rank(Art::Seal) == 3, "merge into tier three");
    g.offers[0] = {Art::Seal, 1};
    check(!g.buy(0), "maximum rank");
    for (int i = 0; i < 4; ++i) g.lock(i);
    check(!g.reroll(), "all locked costs nothing");
}

void bossGate() {
    Run g;
    g.start(1, 1, 28);
    g.foes.clear();
    g.screen = Screen::Shop;
    g.wave = 7;
    g.depart();
    g.elapsed = 200;
    g.tick(dt, {});
    check(g.screen == Screen::Battle && g.boss(), "timer cannot skip boss");
    for (int phase = 0; phase < 3; ++phase) {
        auto &b = g.foes.front();
        b.birth = b.shield = 0;
        b.hp = 1;
        g.player.energy = 100;
        g.player.cast = 0;
        g.tick(dt, {{}, false, true});
        if (phase < 2) check(g.boss() && g.boss()->phase == phase + 1, "phase cannot be skipped");
    }
    check(g.screen == Screen::Victory && !g.boss(), "final phase victory");
}

void campaign(int hero, int treasure) {
    Run g;
    g.start(hero, 0, 1);
    int shops = 0;
    for (int i = 0; i < 120 * 450; ++i) {
        if (g.screen == Screen::Blessing) {
            int choice = 0;
            for (int j = 0; j < 3; ++j)
                if (g.blessings[j] == Art::Power || g.blessings[j] == Art::Haste) choice = j;
            g.choose(g.wave == 4 ? treasure : choice);
        } else if (g.screen == Screen::Shop) {
            ++shops;
            for (int j = 0; j < 4; ++j) g.buy(j);
            g.depart();
        } else if (g.screen == Screen::Battle) {
            float t = g.elapsed;
            Vector2 path = g.bossWave() ? Vector2{center.x + 305 * std::sin(.76f*t), 520 + 130 * std::sin(.93f*t)}
                                        : center + Vector2{310 * std::sin(.8f*t), 210 * std::cos(.9f*t)};
            bool danger = false;
            for (auto &b : g.bullets) if (Vector2Distance(b.pos, g.player.pos) < 22) danger = true;
            for (auto &f : g.foes) if (Vector2Distance(f.pos, g.player.pos) < f.radius + 14) danger = true;
            g.tick(dt, {path - g.player.pos, false, danger && g.player.immunity < .05f});
            check(g.player.weapons.size() <= slotCount && g.player.coins >= 0 && g.player.energy <= 200, "inventory limits");
        } else break;
    }
    std::printf("hero=%d treasure=%d wave=%d kills=%d grazes=%d score=%d\n",
                hero, treasure, g.wave, g.kills, g.grazes, g.score);
    check(shops == 7 && g.screen == Screen::Victory && g.player.treasure, "full campaign");
}
}

int main() {
    movementAndGraze();
    shop();
    bossGate();
    campaign(0, 0);
    campaign(1, 2);
}
