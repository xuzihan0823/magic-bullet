#include "view.h"
#include "glyphs.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace moon {
namespace {
Font fontFace(const char *file, int size) {
    int bytes = 0;
    auto *data = LoadFileData(file, &bytes);
    if (!data || bytes < 16) throw std::runtime_error("Cannot read font");
    // TTC table offsets are absolute. Expose its first face to raylib's single-font loader.
    if (!std::memcmp(data, "ttcf", 4)) {
        uint32_t off = (uint32_t(data[12]) << 24) | (data[13] << 16) | (data[14] << 8) | data[15];
        if (off > unsigned(bytes - 12)) throw std::runtime_error("Invalid font collection");
        uint32_t n = 12 + 16 * (data[off+4] * 256 + data[off+5]);
        if (n > bytes - off) throw std::runtime_error("Invalid font tables");
        std::memmove(data, data + off, n);
    }
    std::vector<int> points;
    for (int i = 32; i < 127; ++i) points.push_back(i);
    for (const char *s = glyphs; *s;) {
        int len;
        int cp = GetCodepointNext(s, &len);
        if (std::find(points.begin(), points.end(), cp) == points.end()) points.push_back(cp);
        s += len;
    }
    Font font = LoadFontFromMemory(".ttf", data, bytes, size, points.data(), int(points.size()));
    UnloadFileData(data);
    if (!font.texture.id || font.texture.id == GetFontDefault().texture.id)
        throw std::runtime_error("Cannot rasterize CJK font");
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    return font;
}
}

View::View() {
    const char *path = nullptr;
    for (auto file : {"assets/fonts/cjk.ttf", "/System/Library/Fonts/Hiragino Sans GB.ttc",
                      "/System/Library/Fonts/STHeiti Medium.ttc", "C:/Windows/Fonts/msyh.ttc",
                      "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
                      "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc"}) {
        if (FileExists(file)) { path = file; break; }
    }
    if (!path) throw std::runtime_error("Missing Chinese font. Install a CJK font or provide assets/fonts/cjk.ttf");
    body = fontFace(path, 40);
    const char *song = "/System/Library/Fonts/Supplemental/Songti.ttc";
    title = fontFace(FileExists(song) ? song : path, 106);
    people = LoadTexture("assets/character_and_spell.png");
    monsters = LoadTexture("assets/enemies.png");
    if (!people.id || !monsters.id) throw std::runtime_error("Missing game sprites");
    scenery = makeScenery();
}

View::~View() {
    UnloadRenderTexture(scenery);
    UnloadTexture(monsters);
    UnloadTexture(people);
    UnloadFont(body);
    UnloadFont(title);
}

void View::text(const char *s, float x, float y, float size, Color color,
                float align, bool heading, float spacing) const {
    const Font &face = heading ? title : body;
    float h = size * face.baseSize / GetGlyphInfo(face, 0x6708).advanceX;
    if (align) x -= MeasureTextEx(face, s, h, spacing).x * align;
    Vector2 origin{std::round(x), std::round(y - .5f * h)};
    DrawTextEx(face, s, origin, h, spacing, color);
    if (heading) DrawTextEx(face, s, origin + Vector2{size > 60 ? 1.4f : .65f, 0}, h, spacing, color);
}

void jewel(Vector2 p, float r, Color color) {
    DrawPoly(p, 4, r, 0, color);
    DrawPoly(p, 4, .55f * r, 0, ink);
    DrawPoly(p, 4, r * .3f, 0, paper);
}

void glint(Vector2 p, float r, Color color) {
    for (int i = 0; i < 4; ++i) {
        float a = i * PI / 2;
        DrawTriangle(p + polar(a, r), p + polar(a - PI / 2, r * .22f),
                     p + polar(a + PI / 2, r * .22f), color);
    }
}

void frame(Rectangle r, Color edge, Color fill) {
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 1, edge);
    for (int i : {0, 1}) for (int j : {0, 1}) {
        Vector2 p{r.x + r.width * i, r.y + r.height * j};
        DrawLineEx(p, p + Vector2{i ? -16.f : 16.f, 0}, 3, edge);
        DrawLineEx(p, p + Vector2{0, j ? -16.f : 16.f}, 3, edge);
    }
}

void seal(Vector2 p, float r, float angle, Color color) {
    DrawCircleLinesV(p, r, color);
    DrawCircleLinesV(p, .88f * r, color);
    for (int i = 0; i < 3; ++i)
        DrawPolyLines(p, 4, r * .98f, angle * RAD2DEG + i * 30, color);
    for (int i = 0; i < 12; ++i)
        DrawPoly(p + polar(angle + i * PI / 6, r), 4, 2 + r * .022f, angle * RAD2DEG, color);
}

void bar(Rectangle r, float amount, Color c) {
    DrawRectangleRec(r, {57, 48, 80, 255});
    r.width *= std::clamp(amount, 0.f, 1.f);
    if (r.width > 0) {
        DrawRectangleRec(r, c);
        r.height = 2;
        DrawRectangleRec(r, Fade(WHITE, .35f));
    }
}

void View::button(Rectangle r, const char *name, bool hot, bool primary, float size) const {
    if (primary) {
        DrawRectangleRec({r.x, r.y + 5, r.width, r.height}, {92, 29, 53, 255});
        frame(r, hot ? paper : gold, hot ? Color{212, 66, 88, 255} : Color{183, 45, 71, 255});
        DrawRectangleLinesEx({r.x + 5, r.y + 5, r.width - 10, r.height - 10}, 1, Fade(gold, .48f));
        for (int i : {-1, 1}) jewel({r.x + r.width / 2 + i * (r.width * .5f - 24), r.y + r.height / 2}, 7, gold);
    } else frame(r, hot ? gold : line, hot ? Color{60, 42, 72, 255} : Fade(panel, .92f));
    text(name, r.x + r.width / 2, r.y + r.height / 2, size, hot && !primary ? gold : paper, .5f);
}

void View::hero(Vector2 p, int who, int dir, float h, float t, Color tint) const {
    float x = (who ? 280.f : 16.f) + 32 * (int(t * 8) % 8);
    Rectangle src{x, 16.f + 48 * dir, 32, 48};
    float w = h * 2 / 3;
    DrawTexturePro(people, src, {p.x, p.y, w, h}, {w / 2, h / 2}, 0, tint);
}

void View::item(Art art, Vector2 p, float r, float rotation) const {
    auto c = info(art).color;
    int id = static_cast<int>(art);
    if (art == Art::Seal || art == Art::Comet || art == Art::Orbit || art == Art::Frost) {
        Rectangle src = {16, 210, 64, 60};
        if (art == Art::Comet) src = {344, 253, 32, 18};
        if (art == Art::Orbit) src = {80, 160, 16, 16};
        if (art == Art::Frost) src = {343, 209, 32, 31};
        float h = r * (art == Art::Comet ? 1.2f : 2.f);
        DrawTexturePro(people, src, {p.x, p.y, r * 2, h}, {r, h * .5f},
                       rotation + (art == Art::Comet ? -40.f : 0.f), WHITE);
    } else if (art == Art::Fan) {
        for (int j = -2; j <= 2; ++j) {
            float a = j * .49f - PI / 2;
            Vector2 base = p + Vector2{0, r * .64f};
            DrawLineEx(base, base + polar(a, r * 1.53f), r * .29f, c);
            DrawLineEx(base, base + polar(a, r), r * .11f, gold);
        }
    } else if (art == Art::Heart || art == Art::Heal) {
        DrawCircleV(p, r, Fade(c, .17f));
        for (float a : {0.f, 90.f}) DrawRectanglePro({p.x, p.y, 1.6f * r, .54f * r}, {.8f * r, .27f * r}, a, c);
    } else if (art == Art::Chain) {
        const Vector2 pts[] = {{.43f,-1},{-.52f,.11f},{.33f,.02f},{-.36f,1}};
        for (int i = 0; i < 3; ++i) DrawLineEx(p + pts[i] * r, p + pts[i+1] * r, .25f * r, c);
    } else {
        for (int i = 0; i < 2; ++i)
            DrawPolyLinesEx(p, 3 + (id % 5), r, i * 45.f, std::max(1.f, r * .08f), c);
        glint(p, .7f * r, paper);
    }
}

void View::landscape(float t, bool dim) const {
    DrawTexturePro(scenery.texture, {0, 0, 640, -400}, {0, 0, width, height}, {}, 0, WHITE);
    for (int i = 0; i < 70; ++i) {
        float y = std::fmod(i * 131.f + t * (15 + i % 17), 835.f) - 20;
        float x = std::fmod(i * 347.f + 1350 - std::fmod(t * 24, 1350.f) + 25 * std::sin(i + t + y * .005f), 1350.f);
        float r = 2 + i % 6;
        DrawRectanglePro({x, y, r * 1.6f, r * .75f}, {r, r * .4f}, t * 62 + i * 77,
                         Fade(i % 2 ? rose : paper, x < 520 ? .18f : .72f));
    }
    if (dim) DrawRectangle(0, 0, width, height, Fade(ink, .84f));
}

void View::draw(const Run &g, const UI &ui) {
    if (g.screen == Screen::Title) front(g, ui);
    else if (g.screen == Screen::Guide) guide(ui);
    else if (g.screen == Screen::Blessing || g.screen == Screen::Shop) intermission(g, ui);
    else {
        battle(g, ui);
        if (g.screen != Screen::Battle) result(g, ui);
    }
}
} // namespace moon
