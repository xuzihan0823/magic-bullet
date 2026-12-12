#include "view.h"
#include <algorithm>
#include <cmath>

namespace moon {
namespace {
void drawBullet(const Bullet &b) {
    constexpr Color hot[] = {{255, 64, 105, 255}, {182, 106, 255, 255}, {255, 139, 57, 255}};
    auto c = hot[b.style];
    float r = b.radius;
    DrawCircleV(b.pos, r + 3, {32, 12, 44, 219});
    DrawCircleV(b.pos, r + 1.5f, c);
    DrawCircleV(b.pos, r - .8f, ColorBrightness(c, .55f));
    DrawCircleV(b.pos, r * .52f, WHITE);
    if (b.grazed) DrawCircleLinesV(b.pos, r + 3, gold);
}

void effects(const Effect &fx) {
    const auto p = fx.pos;
    float u = 1 - fx.time / fx.duration;
    Color c = Fade(fx.color, 1 - u);
    float size = fx.size * u;
    if (fx.type == Fx::Ring) {
        DrawRing(p, std::max(0.f, size - 3), size + 1, 0, 360, 96, c);
        DrawCircleLinesV(p, size * .92f, c);
    } else if (fx.type == Fx::Arc) {
        Vector2 last = p;
        for (int i = 1; i <= 8; ++i) {
            Vector2 pos = Vector2Lerp(p, fx.end, i / 8.f);
            if (i < 8) pos += polar(i * 3.5f + u, 12);
            DrawLineEx(last, pos, 4, c);
            DrawLineEx(last, pos, 1, Fade(WHITE, 1 - u));
            last = pos;
        }
    } else {
        for (int j = 0; j < 9; ++j) {
            float angle = j * PI * 2 / 9;
            auto q = p + polar(angle, size * (j % 2 ? 1 : 1.4f));
            DrawLineEx(q, q + polar(angle, 10 * (1 - u)), 2.6f, c);
        }
    }
}
}

void View::enemy(const FoeState &f, float t) const {
    Vector2 p = f.pos;
    if (f.birth > 0) {
        seal(p, f.radius + 25 * f.birth, 3 * t, Fade(rose, .59f));
        glint(p, 8, rose);
        return;
    }
    const int anim = int(f.age * 7);
    Rectangle src{};
    float h = 48;
    switch (f.kind) {
        case Foe::Moth: src = {8.f + 80 * (anim % 6), 35, 73, 83}; h = 43; break;
        case Foe::Archer: src = {8.f + 64 * (anim % 8), 636, 49, 86}; break;
        case Foe::Charger: src = {8.f + 64 * (anim % 7), 1006, 52, 84}; h = 56; break;
        case Foe::Bloom: src = {4.f + 64 * (anim % 4), 922, 60, 55}; h = 45; break;
        case Foe::Guard: src = {8.f + 64 * (anim % 4), 338, 56, 78}; h = 96; break;
        case Foe::Queen:
            src = f.phase == 2 ? Rectangle{8.f + 82 * (anim % 4), 2876, 74, 93}
                               : Rectangle{8.f + 98 * (anim % 5), 2298, 97, 109};
            h = 113;
            break;
    }
    if (f.boss()) {
        DrawCircleGradient(p, 125, {167, 68, 170, 163}, {131, 48, 140, 0});
        seal(p, 77, t * .34f, Fade(gold, .6f));
        seal(p, 92, -t * .18f, Fade(rose, .44f));
    }
    if (f.dash > .44f) {
        DrawLineEx(p, p + f.aim * 233, 22, Fade(rose, .15f));
        DrawLineEx(p, p + f.aim * 233, 2, Fade(rose, .76f));
    } else if (f.dash > 0) DrawLineEx(p, p - f.aim * 40, 16, Fade(rose, .3f));
    if (f.fire < .25f && f.kind != Foe::Charger && f.kind != Foe::Moth)
        DrawCircleLinesV(p, f.radius + std::max(0.f, f.fire) * 52, rose);
    float w = src.width * h / src.height;
    DrawEllipse(int(p.x), int(p.y + .46f * h), w * .42f, h * .1f, Fade(BLACK, .43f));
    if (f.chill > 0) DrawCircleV(p, f.radius + 7, Fade(mint, .19f));
    DrawTexturePro(monsters, src, {p.x, p.y, w, h}, {w / 2, h / 2}, 0,
                   f.flash > 0 ? Color{255, 146, 178, 255} : WHITE);
    if (f.shield > 0) DrawCircleLinesV(p, f.radius + 9, mint);
    if (!f.boss() && f.hp < f.maximum)
        bar({p.x - 16, p.y + h / 2 + 4, 32, 3}, f.hp / f.maximum, rose);
}

void View::actor(const Run &g) const {
    const auto &pl = g.player;
    const auto p = pl.pos;
    const float t = g.elapsed;
    const int rank = pl.rank(Art::Orbit);
    if (rank) {
        DrawCircleLinesV(p, 76, Fade(rose, .29f));
        for (int i = 0; i <= rank; ++i)
            item(Art::Orbit, p + polar(t * 3 + i * PI * 2 / (rank + 1), 76), 13, t * 180);
    }
    for (int i = 0; i < int(pl.weapons.size()); ++i) {
        auto q = g.satellite(i);
        DrawCircleV(q, 11, Fade(ink, .74f));
        item(pl.weapons[i].art, q, 8);
    }
    if (pl.cast > 0) seal(p, 64 + 110 * (1 - pl.cast), t, Fade(mint, pl.cast));
    DrawCircleGradient(p, 55, {121, 255, 235, 87}, {109, 226, 243, 0});
    int row = pl.move.x < -.1f ? 1 : pl.move.x > .1f ? 2 : 0;
    hero(p, g.hero, row, 65, t, Fade(WHITE, pl.immunity > 0 && int(t * 12) % 2 ? .55f : 1.f));
    if (pl.immunity > 0) DrawRing(p, 30, 32, -90, -90 + 187 * pl.immunity, 56, mint);
    if (pl.focused) {
        DrawCircleLinesV(p, grazeRadius, mint);
        for (int j = 0; j < 4; ++j) {
            float a = j * PI / 2 + t * 1.5f;
            DrawLineEx(p + polar(a, grazeRadius - 3), p + polar(a, grazeRadius + 4), 2, mint);
        }
    }
}

void View::hud(const Run &g, const UI &ui) const {
    auto &p = g.player;
    const auto *b = g.boss();
    DrawRectangleGradientV(995, 0, 285, height, {39, 30, 62, 255}, ink);
    DrawLine(995, 0, 995, height, line);
    text("M O O N V E I L", 1020, 44, 15, gold, 0, false, 2);
    text(TextFormat("%02d / 08", g.wave), 1245, 44, 17, muted, 1);
    text(waveName(g.wave), 1020, 101, 31, paper, 0, true, 2);
    if (!g.bossWave()) {
        text(TextFormat("%02ds", g.remaining()), 1246, 101, 26, g.remaining() <= 5 ? rose : gold, 1);
        bar({1020, 139, 224, 6}, 1 - g.elapsed / g.duration, gold);
    } else if (b) {
        text("首领", 1245, 100, 17, rose, 1);
        bar({1020, 139, 224, 6}, b->hp / b->maximum, rose);
        bar({32, 12, fieldW, 8}, b->hp / b->maximum, rose);
        int parts = g.wave == 4 ? 2 : 3;
        for (int i = 1; i < parts; ++i) jewel({32 + fieldW * i / parts, 16}, 6, gold);
        text(phaseName(g.wave, b->phase), 1020, 169, 16, gold);
        text(TextFormat("%.0f%%", 100 * b->hp / b->maximum), 1245, 169, 16, rose, 1);
    }
    if (!g.bossWave()) {
        for (int i = 1; i <= lastWave; ++i)
            DrawPoly({1025.f + (i - 1) * 30, 168}, 4, i % 4 == 0 ? 8 : 5, 0, i <= g.wave ? gold : line);
    }
    text("生命", 1020, 215, 18, paper);
    text(TextFormat("%d / %d", p.hp, p.maxHP), 1245, 215, 19, rose, 1);
    for (int i = 0; i < p.maxHP; ++i) {
        float w = 228.f / p.maxHP;
        DrawRectangleRec({1020 + i * w, 238, w - 4, 12}, i < p.hp ? rose : line);
    }
    text("灵力", 1020, 283, 18, paper);
    text(TextFormat("%d / 200", int(p.energy)), 1245, 283, 18, mint, 1);
    for (int i = 0; i < 2; ++i) bar({1020.f + i * 114, 306, 110, 10}, (p.energy - 100 * i) / 100, mint);
    const bool ready = p.energy >= p.burstCost();
    if (p.burstCost() != 100) {
        for (int cost = p.burstCost(); cost <= 200; cost += p.burstCost())
            DrawRectangle(1019 + int(cost * 1.14f), 303, 2, 16, paper);
    }
    text(ready ? "空格  ·  释放符卡" : "擦弹回灵", 1132, 346, 17, ready ? mint : muted, .5f);
    DrawLine(1020, 377, 1245, 377, line);
    text("灵晶", 1020, 409, 17, muted);
    text(TextFormat("%d", p.coins), 1108, 409, 21, mint, 1);
    text("擦弹", 1154, 409, 17, muted);
    text(TextFormat("%d", g.grazes), 1245, 409, 21, gold, 1);
    text("随身法器", 1020, 466, 18, paper);
    if (p.treasure) text(info(*p.treasure).name, 1245, 466, 17, gold, 1);
    else text(TextFormat("%d / 6", int(p.weapons.size())), 1245, 466, 17, muted, 1);
    for (int i = 0; i < slotCount; ++i) {
        Vector2 q{1052.f + (i % 3) * 80, 527.f + (i / 3) * 73};
        frame({q.x - 32, q.y - 30, 63, 60}, line, Fade(ink, .7f));
        if (i < int(p.weapons.size())) {
            const auto &w = p.weapons[i];
            item(w.art, q - Vector2{0, 5}, 15);
            for (int j = 0; j < 3; ++j) DrawPoly(q + Vector2{(j - 1) * 12.f, 20}, 4, 4, 0, j < w.rank ? gold : line);
        } else glint(q, 7, line);
    }
    text(TextFormat("得分    %07d", g.score), 1132, 667, 18, gold, .5f);
    button(layout::pause, "暂停     ESC", ui.over(layout::pause), false, 17);
    text("移动  WASD     低速  SHIFT", 1132, 773, 14, muted, .5f);
}

void View::battle(const Run &g, const UI &ui) const {
    const auto &p = g.player;
    float t = g.elapsed;
    frame({28, 28, fieldW + 8, fieldH + 8}, {155, 112, 116, 255}, panel);
    BeginScissorMode(32, 32, fieldW, fieldH);
    BeginMode2D(Camera2D{{32, 32}, {}, 0, 1});
    DrawTexturePro(scenery.texture, {198, 0, 442, -400}, {0, 0, fieldW, fieldH}, {}, 0, WHITE);
    DrawRectangle(0, 0, fieldW, fieldH, g.bossWave() ? Color{26, 10, 37, 207} : Color{12, 14, 40, 202});
    seal(center, 293, t * .022f, Fade(violet, .12f));
    for (int i = 0; i < 46; ++i) {
        float y = std::fmod(147.f * i + t * 18, fieldH);
        float x = std::fmod(259.f * i + 73 + 44 * std::sin(.75f * t + i), fieldW);
        DrawRectanglePro({x, y, 7, 3}, {3, 2}, 35 * t + 51 * i, Fade(rose, .34f));
    }
    for (auto q : g.gems) {
        DrawCircleV(q, 10, Fade(mint, .14f));
        jewel(q, 7, mint);
    }
    for (auto &f : g.foes) enemy(f, t);
    for (auto &s : g.shots) {
        auto dir = Vector2Normalize(s.vel);
        const auto c = info(s.kind).color;
        float len = s.kind == Art::Comet ? 50 : 16;
        DrawLineEx(s.pos, s.pos - dir * len, 5, Fade(c, .55f));
        if (s.kind == Art::Frost) item(Art::Frost, s.pos, 11);
        else {
            Rectangle src = s.kind == Art::Comet ? Rectangle{344, 253, 32, 18} : Rectangle{280, 160, 32, 16};
            DrawTexturePro(people, src, {s.pos.x, s.pos.y, 25, 13}, {13, 6},
                           std::atan2(dir.y, dir.x) * RAD2DEG, s.kind == Art::Fan ? violet : WHITE);
        }
    }
    for (const auto &fx : g.effects) {
        const float life = fx.time / fx.duration;
        if (fx.type == Fx::Strike || fx.type == Fx::Graze) {
            bool graze = fx.type == Fx::Graze;
            text(graze ? "擦弹" : TextFormat("%d", fx.value), fx.pos.x, fx.pos.y - 24 * (1 - life),
                 fx.size, Fade(fx.color, std::min(1.f, life * 2)), .5f);
        } else effects(fx);
    }
    actor(g);
    for (auto &b : g.bullets) drawBullet(b);
    DrawCircleV(p.pos, coreRadius + 2, ink);
    DrawCircleV(p.pos, coreRadius, WHITE);
    if (g.banner > 0) {
        const auto *leader = g.boss();
        auto name = leader ? phaseName(g.wave, leader->phase) : waveName(g.wave);
        float alpha = std::min(1.f, g.banner * 3);
        DrawRectangleGradientH(135, 253, 333, 72, Fade(ink, 0), Fade(ink, .75f * alpha));
        DrawRectangleGradientH(468, 253, 333, 72, Fade(ink, .75f * alpha), Fade(ink, 0));
        text(leader ? TextFormat("符卡   /   %s", name) : TextFormat("第 %02d 波   /   %s", g.wave, name),
             center.x, 289, 29, Fade(gold, alpha), .5f, true, 2);
    }
    if (p.hurt > 0) {
        auto c = Fade(rose, p.hurt * 1.3f);
        DrawRectangleGradientV(0, 0, fieldW, 80, c, Fade(rose, 0));
        DrawRectangleGradientV(0, fieldH - 80, fieldW, 80, Fade(rose, 0), c);
        DrawRectangleLinesEx({0, 0, fieldW, fieldH}, 5, c);
    }
    EndMode2D();
    EndScissorMode();
    hud(g, ui);
}
} // namespace moon
