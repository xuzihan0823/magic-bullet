#include "view.h"
#include <cmath>

namespace moon {
namespace {
const char *modes[] = {"初月", "弦月", "满月"};
void rule(int x, int y, int w) {
    DrawLine(x, y, x + w, y, line);
    DrawPoly({float(x), float(y)}, 4, 3, 0, gold);
    DrawPoly({float(x + w), float(y)}, 4, 3, 0, gold);
}
}

void View::front(const Run &g, const UI &ui) const {
    const float t = ui.clock;
    landscape(t, false);
    const Vector2 p{908, 248 + std::sin(t * 2.3f) * 9};
    for (int i = 0; i < 8; ++i) {
        float a = i * PI / 4 + t * .49f;
        Vector2 q = p + polar(a, 132);
        DrawCircleGradient(q, 29, {255, 132, 97, 155}, {247, 96, 103, 0});
        if (i % 2 == 0) item(g.hero ? Art::Comet : Art::Seal, q, 14, a * RAD2DEG + 30);
        else glint(q, 9 + 4 * std::sin(4 * t), {196, 63, 85, 255});
    }
    hero(p, g.hero, 0, 195, t);
    text("M O O N V E I L", 88, 86, 18, gold, 0, false, 3);
    rule(301, 86, 181);
    text("月隐花阵",  80, 168, 98, {109, 37, 68, 255}, 0, true, 3);
    text("月隐花阵", 80, 164, 98, paper, 0, true, 3);
    text("选择行者", 88, 261, 18, gold, 0, false, 2);
    text("A / D   切换", 484, 261, 15, muted, 1);
    for (int i = 0; i < 2; ++i) {
        auto r = layout::character(i);
        bool active = g.hero == i;
        frame(r, active ? gold : ui.over(r) ? paper : line,
              active ? Color{85, 39, 65, 245} : Fade(panel, .94f));
        if (active) DrawRectangle(int(r.x), int(r.y), 5, int(r.height), gold);
        hero({r.x + 40, r.y + 43}, i, 0, 68, active ? t : 0);
        text(i ? "星术师" : "御符师", r.x + 78, r.y + 28, 23, active ? paper : muted, 0, true, 1);
        text(i ? "贯穿  /  暴击" : "追踪  /  回灵", r.x + 78, r.y + 58, 14, active ? gold : muted);
    }
    text("试炼难度", 88, 414, 18, gold, 0, false, 2);
    text("W / S   切换", 484, 414, 15, muted, 1);
    for (int i = 0; i < 3; ++i) {
        auto r = layout::mode(i);
        bool on = g.difficulty == i;
        frame(r, on ? gold : ui.over(r) ? paper : line, on ? Color{87, 52, 77, 255} : Fade(panel, .95f));
        const char *levels[] = {"初月 · 易", "弦月 · 中", "满月 · 难"};
        text(levels[i], r.x + 62, r.y + 23, 17, on ? gold : muted, .5f, false, 1);
    }
    button(layout::start, "启程    ENTER", ui.over(layout::start), true, 24);
    button(layout::guide, "玩法    H", ui.over(layout::guide), false, 18);
    button(layout::quit, "退出    ESC", ui.over(layout::quit), false, 18);
    button(layout::mute, ui.quiet ? "静音   M" : "声音   M", ui.over(layout::mute), false, 16);
    text(TextFormat("最高分   %07d", ui.best), 88, 738, 17, muted);
    text("八夜试炼    /    弹幕生存", 1227, 738, 17, paper, 1, false, 1);
}

void View::guide(const UI &ui) const {
    landscape(ui.clock, true);
    frame({165, 64, 950, 672}, line, Fade(ink, .77f));
    text("行者手记", 640, 139, 50, paper, .5f, true, 5);
    rule(225, 200, 830);
    const char *keys[] = {"WASD  /  方向键", "按住 SHIFT", "擦弹", "空格", "灵晶与法器", "通关"};
    const char *hints[] = {"移动，法器自动瞄准。只要护住身上的白点。", "低速移动，显示擦弹圈，收束千羽扇。",
                           "让敌弹擦过白点。每颗回灵，每 3 次获得 1 灵晶。", "消耗 100 灵力，清弹、伤敌、吸取灵晶并短暂无敌。",
                           "拾取青色晶体。波间购买法器，同名升阶，最高三阶。", "撑过倒计时，第 4、8 波须击破首领。阵亡后重新启程。"};
    for (int i = 0; i < 6; ++i) {
        text(keys[i], 236, 244 + 50 * i, 19, gold);
        text(hints[i], 458, 244 + 50 * i, 19);
    }
    rule(225, 535, 830);
    text("ESC   暂停      /      F   全屏      /      M   声音", 640, 571, 17, mint, .5f);
    text("Sprites: ZUN / Team Shanghai Alice     ·     Player sheet: Saigyou R.", 640, 603, 14, muted, .5f);
    button(layout::back, "返回    ENTER", ui.over(layout::back), true);
}

void View::intermission(const Run &g, const UI &ui) const {
    landscape(ui.clock, true);
    const auto &p = g.player;
    bool choose = g.screen == Screen::Blessing;
    text(TextFormat("第 %02d 波   /   %s", g.wave, waveName(g.wave)), 102, 73, 20, gold);
    text(choose ? (g.wave == 4 ? "镜湖秘宝" : "花神赐福") : "月下商店", 640, 85, 49, paper, .5f, true, 4);
    jewel({1009, 72}, 12, mint);
    text(TextFormat("灵晶   %d", p.coins), 1036, 72, 24, mint);
    text(TextFormat("生命  %d / %d", p.hp, p.maxHP), 1036, 110, 18, rose);
    if (choose) {
        text(TextFormat("击破  %d      擦弹  %d      结算  +%d 灵晶", g.waveKills, g.waveGrazes, g.earnings),
             640, 169, 19, muted, .5f);
        for (int i = 0; i < 3; ++i) {
            auto r = layout::pick(i);
            Art art = g.blessings[i];
            bool hot = i == ui.selection;
            float x = r.x + r.width / 2;
            Color c = info(art).color;
            frame(r, hot ? gold : line, hot ? Color{58, 37, 69, 255} : panel);
            DrawRectangleGradientV(int(r.x + 2), int(r.y + 2), int(r.width - 4), 192, Fade(c, .10f), Fade(c, 0));
            text(TextFormat("0%d", i + 1), r.x + 20, 267, 17, hot ? gold : muted);
            seal({x, 359}, 68, ui.clock * .25f, Fade(c, .46f));
            item(art, {x, 359}, 39);
            text(info(art).name, x, 464, 35, c, .5f, true, 3);
            text(info(art).detail, x, 516, 18, paper, .5f);
            if (hot) jewel({x, r.y + r.height}, 11, gold);
        }
        text(g.wave == 4 ? "选择一件秘宝，持续到本局结束" : "免费选择一项赐福", 640, 659, 23, gold, .5f);
        text("按 1 / 2 / 3 或点击选择    ·    方向键切换，回车确认", 640, 710, 17, muted, .5f);
        return;
    }
    text("购买同名法器可升阶，右键锁定商品直到解锁或买入", 640, 140, 16, muted, .5f);
    for (int i = 0; i < 4; ++i) {
        auto r = layout::offer(i);
        const auto &o = g.offers[i];
        float x = r.x + r.width / 2;
        Color c = o.sold ? muted : info(o.art).color;
        bool hot = ui.over(r) && !o.sold;
        frame(r, hot ? paper : o.locked ? gold : line, hot ? Color{59, 39, 74, 255} : panel);
        text(TextFormat("%d", i + 1), r.x + 18, 208, 18, gold);
        const char *tag = isWeapon(o.art) ? TextFormat("法器  %s", p.rank(o.art) ? "升阶" : "新") : "增益";
        text(o.locked ? "已锁定" : tag, r.x + 232, 208, 15, o.locked ? gold : muted, 1);
        seal({x, 275}, 45, ui.clock * .3f, Fade(c, .4f));
        item(o.art, {x, 275}, 26);
        text(info(o.art).name, x, 349, 28, c, .5f, true, 2);
        text(info(o.art).detail, x, 391, 15, paper, .5f);
        rule(int(r.x + 25), 421, 204);
        if (o.sold) {
            DrawRectangleRec(r, Fade(ink, .61f));
            text("已购入", x, 453, 19, muted, .5f);
        } else {
            bool ok = p.coins >= o.price;
            jewel({x - 30, 453}, 10, ok ? mint : rose);
            text(TextFormat("%d", o.price), x - 6, 453, 24, ok ? mint : rose);
        }
    }
    text("随身法器", 102, 550, 20, gold);
    for (int i = 0; i < slotCount; ++i) {
        float x = 235 + i * 158.f;
        if (i >= int(p.weapons.size())) {
            DrawPolyLines({x, 550}, 4, 19, 0, line);
            continue;
        }
        const auto &w = p.weapons[i];
        item(w.art, {x, 550}, 19);
        text(info(w.art).name, x + 30, 541, 16);
        for (int j = 0; j < maxRank; ++j) DrawPoly({x + 35 + j * 14, 565}, 4, 5, 0, j < w.rank ? gold : line);
    }
    text(TextFormat("伤害  %.0f%%    攻速  %.0f%%    暴击  %.0f%%    移速  %.0f    吸取  %.0f    回灵  %.0f%%",
                    p.power * 100, p.haste * 100, p.crit * 100, p.speed, p.magnet, p.charge * 100),
         640, 613, 17, muted, .5f);
    button(layout::refresh, TextFormat("刷新  %d 灵晶   R", g.rerollPrice()), ui.over(layout::refresh), false, 19);
    button(layout::next, TextFormat("第 %02d 波    ENTER", g.wave + 1), ui.over(layout::next), true);
    if (ui.notice > 0) text(ui.message, 616, 693, 19, rose, .5f);
    else text("1 - 4  购买    /    Z X C V  锁定", 616, 693, 18, muted, .5f);
}

void View::result(const Run &g, const UI &ui) const {
    bool paused = g.screen == Screen::Pause;
    bool won = g.screen == Screen::Victory;
    DrawRectangle(0, 0, width, height, Fade(ink, .76f));
    frame({325, 136, 630, 528}, gold, Fade(ink, .95f));
    text(paused ? "暂歇片刻" : won ? "月明花开" : "夜幕降临", 640, 230, 51,
         paused ? paper : won ? gold : rose, .5f, true, 5);
    text(TextFormat("%s   /   第 %02d 波   /   %s", modes[g.difficulty], g.wave, waveName(g.wave)),
         640, 306, 19, muted, .5f);
    rule(401, 347, 478);
    text(TextFormat("得分  %07d       击破  %d       擦弹  %d", g.score, g.kills, g.grazes),
         640, 403, 19, mint, .5f);
    button(layout::resume, paused ? "继续战斗    ENTER" : "再试一次    ENTER", ui.over(layout::resume), true);
    button(layout::home, paused ? "放弃本局    Q" : "回到标题    ESC", ui.over(layout::home), false, 18);
}
} // namespace moon
