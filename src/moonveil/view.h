#pragma once
#include "game.h"

namespace moon {
constexpr int width = 1280, height = 800;
constexpr Color ink{16, 15, 37, 255}, panel{31, 28, 56, 255}, paper{255, 243, 217, 255};
constexpr Color gold{255, 208, 132, 255}, rose{255, 122, 137, 255}, mint{114, 238, 214, 255};
constexpr Color muted{184, 180, 206, 255}, violet{188, 162, 251, 255}, line{82, 71, 103, 255};

namespace layout {
constexpr Rectangle start{88, 530, 396, 70}, guide{88, 615, 186, 48}, quit{298, 615, 186, 48};
constexpr Rectangle resume{445, 470, 390, 62}, home{445, 548, 390, 54}, back{462, 632, 356, 58};
constexpr Rectangle refresh{102, 663, 280, 61}, next{846, 663, 332, 61};
constexpr Rectangle pause{1020, 701, 224, 46}, mute{1104, 33, 136, 42};
inline Rectangle character(int i) { return {88.f + 206 * i, 293, 190, 86}; }
inline Rectangle mode(int i) { return {88.f + 136 * i, 441, 124, 47}; }
inline Rectangle pick(int i) { return {125.f + 352 * i, 238, 326, 346}; }
inline Rectangle offer(int i) { return {102.f + 274 * i, 181, 254, 307}; }
}

struct UI {
    Vector2 mouse{-1, -1};
    int selection = 0, best = 0;
    bool quiet = false;
    float clock = 0, notice = 0;
    const char *message = "";
    bool over(Rectangle r) const { return CheckCollisionPointRec(mouse, r); }
};

class View {
public:
    View();
    ~View();
    void draw(const Run &game, const UI &ui);
private:
    Font body{}, title{};
    Texture2D people{}, monsters{};
    RenderTexture2D scenery{};
    void text(const char *s, float x, float y, float size, Color color = paper,
              float align = 0, bool heading = false, float spacing = 0) const;
    void button(Rectangle r, const char *name, bool hot, bool primary = false, float size = 21) const;
    void hero(Vector2 p, int who, int direction, float height, float t, Color tint = WHITE) const;
    void item(Art art, Vector2 p, float radius, float rotation = 0) const;
    void landscape(float t, bool dim) const;
    void front(const Run &g, const UI &ui) const;
    void guide(const UI &ui) const;
    void intermission(const Run &g, const UI &ui) const;
    void result(const Run &g, const UI &ui) const;
    void battle(const Run &g, const UI &ui) const;
    void enemy(const FoeState &f, float t) const;
    void actor(const Run &g) const;
    void hud(const Run &g, const UI &ui) const;
};

RenderTexture2D makeScenery();
void frame(Rectangle r, Color edge, Color fill);
void jewel(Vector2 p, float r, Color color);
void glint(Vector2 p, float r, Color color);
void seal(Vector2 p, float r, float angle, Color color);
void bar(Rectangle r, float amount, Color c);
} // namespace moon
