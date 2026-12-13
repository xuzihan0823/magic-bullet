#include "background.h"
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace game_bg {
namespace {

constexpr Color night{16, 14, 39, 255};
constexpr Color ink{22, 16, 40, 255};
constexpr Color coral{238, 101, 105, 255};
constexpr Color apricot{255, 197, 130, 255};
constexpr Color rose{255, 122, 137, 255};
constexpr Color paper{255, 243, 217, 255};

RenderTexture2D g_scenery{};
bool g_loaded = false;

struct Painter {
  std::mt19937 rng{685};
  int pick(int a, int b) {
    return std::uniform_int_distribution<int>(a, b)(rng);
  }

  void pine(int x, int y, int h, Color c) {
    DrawRectangle(x - 1, y - h, 2, h, c);
    for (int k = 0; k < h * 4 / 5; ++k) {
      int w = k / 5 + pick(0, 2) + (k % 7) / 2;
      DrawRectangle(x - w, y - h + k, 2 * w + pick(-1, 2), 1, c);
    }
  }

  void ridge(int base, int level, Color c) {
    float noise = 0;
    for (int x = 0; x < 640; ++x) {
      noise = std::clamp(noise + pick(-2, 2) * .5f, -5.f, 5.f);
      float slope = std::sin(x * .024f + level) * 16 +
                    std::sin(x * .065f + level * 3) * 6;
      int y = base + int(noise + slope + std::sin(.012f * x - 3 * level) * 8);
      DrawRectangle(x, y, 1, 291 - y, c);
      if (level >= 1 && pick(0, 5) == 0) {
        pine(x, y + 2, pick(6, 16) * level, c);
      }
    }
  }

  void shrine(int x, int y, int floors, Color c) {
    DrawRectangle(x - 1, y - 19, 2, 22, c);
    for (int i = 1; i <= 4; ++i) {
      DrawRectangle(x - 3, y - 3 * i, 6, 1, c);
    }
    for (int floor = 0; floor < floors; ++floor) {
      int w = 13 + floor * 3;
      DrawRectangle(x - w + 3, y + 6, 2 * w - 6, 20, c);
      for (int j = 4 - w; j < w - 4; j += 4) {
        DrawRectangle(x + j, y + 12, 2, 5, pick(0, 1) ? apricot : coral);
      }
      for (int i = -w - 7; i <= w + 7; ++i) {
        int k = std::abs(i);
        int h = int(std::sqrt(k) * 2.7f) - std::max(0, k - w - 3);
        DrawRectangle(x + i, y + h, 1, 4, c);
      }
      y += 19;
    }
    DrawRectangle(x - 10, y, 20, 55, c);
  }

  void moon() {
    constexpr Vector2 p{454, 126};
    DrawCircleGradient(p, 157, {255, 187, 149, 158}, {255, 141, 134, 0});
    for (int i : {90, 93, 109}) {
      DrawCircleLinesV(p, static_cast<float>(i), Fade(apricot, .66f));
    }
    for (int j = 0; j < 72; ++j) {
      float a = j * PI / 36;
      int r = j % 6 == 0 ? 5 : 1;
      DrawPoly({p.x + 102 * std::cos(a), p.y + 102 * std::sin(a)}, 4,
               static_cast<float>(r), 0, apricot);
    }
    DrawCircleV(p, 82, {255, 226, 175, 255});
    DrawCircleGradient(p, 81, {255, 255, 232, 255}, {255, 221, 172, 255});
    for (int i = 0; i < 270; ++i) {
      int x = pick(-75, 75), y = pick(-75, 75);
      if (x * x + y * y < 4900) {
        DrawEllipse(454 + x, 126 + y, static_cast<float>(pick(2, 10)),
                    static_cast<float>(pick(1, 4)), {245, 174, 128, 19});
      }
    }
  }

  void lamp(int x, int y) {
    DrawCircleGradient({float(x), float(y)}, 40, {255, 124, 63, 170},
                       {255, 60, 53, 0});
    DrawRectangle(x - 5, y - 12, 10, 25, ink);
    DrawRectangle(x - 8, y - 9, 16, 19, {255, 86, 59, 255});
    DrawRectangle(x - 6, y - 9, 12, 19, {255, 144, 74, 255});
    DrawRectangle(x - 3, y - 9, 6, 19, {255, 230, 136, 255});
    for (int i = -6; i < 10; i += 4) {
      DrawRectangle(x - 8, y + i, 16, 1, {180, 46, 45, 95});
    }
    DrawRectangle(x - 1, y + 13, 2, 10, coral);
    DrawRectangle(x - 2, y + 19, 4, 7, {168, 45, 63, 255});
  }

  void gate(int x, int y) {
    constexpr Color red{159, 46, 66, 255};
    constexpr Color shade{71, 27, 56, 255};
    for (int side : {-1, 1}) {
      for (int j = 0; j < 141; ++j) {
        int sx = x + side * (80 + j / 14);
        DrawRectangle(sx - 8, y + j, 17, 1, shade);
        DrawRectangle(sx - 4 - 3 * side, y + j, 9, 1, red);
        DrawRectangle(sx - 7 * side, y + j, 2, 1, coral);
      }
      DrawRectangle(x + side * 90 - 10, y + 119, 21, 21, ink);
      DrawRectangle(x + side * 90 - 15, y + 134, 31, 8, night);
    }
    DrawRectangle(x - 102, y + 25, 205, 10, shade);
    DrawRectangle(x - 101, y + 25, 203, 5, red);
    DrawRectangle(x - 101, y + 25, 203, 1, coral);
    DrawRectangle(x - 9, y + 4, 19, 25, ink);
    DrawRectangleLines(x - 7, y + 7, 15, 20, apricot);
    DrawPoly({float(x), float(y + 17)}, 4, 4, 0, coral);
    for (int i = -123; i <= 123; ++i) {
      int h = i * i / 1240;
      DrawRectangle(x + i, y - h - 6, 1, 15, ink);
      DrawRectangle(x + i, y - h - 6, 1, 1, apricot);
      if (std::abs(i) < 116) {
        DrawRectangle(x + i, y - h + 1, 1, 5, red);
      }
      if (std::abs(i) < 80) {
        int rope = y + 52 - i * i / 340;
        DrawRectangle(x + i, rope, 1, 2, {129, 67, 61, 255});
        if (i % 22 == 0) {
          for (int d = 0; d < 3; ++d) {
            DrawRectangle(x + i - (d % 2) * 3, rope + d * 4, 5, 5, apricot);
          }
        }
      }
    }
    for (int side : {-1, 1}) {
      DrawRectangle(x + 100 * side, y + 32, 2, 22, ink);
      lamp(x + 100 * side, y + 57);
    }
  }

  void blossom(int x, int y, int r) {
    constexpr Color palette[] = {{63, 26, 65, 255},   {115, 38, 76, 255},
                                 {179, 54, 94, 255},  {222, 79, 109, 255},
                                 {249, 132, 143, 255}, {255, 188, 173, 255}};
    for (int k = 0; k < 5; ++k) {
      for (int i = 0; i < r * 2; ++i) {
        int dx = pick(-r, r);
        int dy = pick(-r, r) / 2 - k * 2;
        if (k >= 3 && pick(0, 3) > 0) {
          continue;
        }
        int size = pick(1, 6 - k);
        DrawRectangle(x + dx, y + dy, 2 * size, size, palette[k + pick(0, 1)]);
      }
    }
  }

  void branch(int x, int y, int length, float a, int depth) {
    int dx = int(std::cos(a) * length), dy = int(std::sin(a) * length);
    DrawLineEx({float(x), float(y)}, {float(x + dx), float(y + dy)},
               depth * depth * .72f + 1, ink);
    if (depth <= 2) {
      blossom(x + dx, y + dy, pick(9, 20));
    }
    if (depth == 0) {
      return;
    }
    for (int side : {-1, 1}) {
      branch(x + dx, y + dy, length * 3 / 4, a + side * pick(2, 8) / 10.f,
             depth - 1);
    }
  }

  void paint() {
    DrawRectangleGradientV(0, 0, 640, 180, {14, 15, 50, 255},
                           {101, 62, 122, 255});
    DrawRectangleGradientV(0, 180, 640, 115, {101, 62, 122, 255},
                           {254, 142, 117, 255});
    for (int i = 0; i < 650; ++i) {
      int x = pick(0, 639), y = pick(0, 200);
      DrawRectangle(x, y, 1, 1, Fade(apricot, pick(15, 98) / 100.f));
      if (i % 39 == 0) {
        DrawLine(x - 2, y, x + 3, y, apricot);
        DrawLine(x, y - 3, x, y + 4, apricot);
      }
    }
    moon();
    for (int i = 0; i < 48; ++i) {
      int x = pick(70, 700), y = pick(55, 267);
      for (int j = 0; j < 10; ++j) {
        auto cloud =
            y > 175 ? Color{255, 165, 143, 50} : Color{222, 147, 185, 28};
        DrawRectangle(x - pick(0, 62), y + pick(0, 11), pick(12, 69),
                      pick(1, 4), cloud);
      }
    }
    ridge(225, 0, {138, 77, 126, 255});
    ridge(253, 1, {84, 52, 99, 255});
    shrine(303, 165, 4, {53, 32, 80, 255});
    shrine(564, 218, 2, {49, 35, 83, 255});
    ridge(278, 2, {48, 38, 85, 255});
    DrawRectangleGradientV(0, 287, 640, 113, {119, 73, 128, 255}, night);
    for (int i = 0; i < 900; ++i) {
      int x = pick(0, 639), y = pick(287, 396);
      DrawRectangle(x, y, pick(3, 30), 1,
                    Fade(std::abs(x - 448) < 48 ? apricot : lilacWater,
                         pick(1, 6) * .075f));
    }
    gate(454, 189);
    for (int y = 322; y < 400; ++y) {
      int w = 115 + (y - 322) * 3;
      DrawRectangle(454 - w, y, w * 2, 1,
                    y % 10 == 0 ? Color{81, 46, 84, 255} : ink);
    }
    for (int i = 0; i < 220; ++i) {
      DrawRectangle(pick(150, 640), pick(324, 399), pick(2, 7), 2,
                    Fade(coral, pick(10, 75) * .01f));
    }
    for (int x : {306, 595}) {
      DrawRectangle(x - 7, 287, 14, 53, night);
      DrawRectangle(x - 14, 278, 28, 18, night);
      DrawRectangle(x - 11, 279, 22, 14, coral);
      DrawRectangle(x - 7, 279, 14, 14, apricot);
      DrawRectangle(x - 1, 279, 3, 14, ink);
      DrawTriangle({float(x), 258}, {float(x - 24), 278}, {float(x + 24), 278},
                   night);
      DrawCircleGradient({float(x), 286.0f}, 36, {255, 129, 60, 115},
                         {255, 70, 52, 0});
    }
    branch(661, 174, 83, -1.89f, 5);
    branch(665, 14, 56, 3.02f, 4);
    branch(217, -10, 45, .29f, 4);
    DrawRectangleGradientH(0, 0, 398, 400, {13, 12, 34, 255}, {13, 12, 34, 0});
    DrawRectangleGradientH(0, 0, 305, 400, {13, 12, 34, 245}, {13, 12, 34, 0});
    DrawRectangleGradientV(0, 320, 640, 80, {14, 12, 36, 0}, {14, 12, 36, 218});
  }

  static constexpr Color lilacWater{190, 157, 239, 255};
};

} // namespace

void load() {
  if (g_loaded) {
    return;
  }
  g_scenery = LoadRenderTexture(640, 400);
  BeginTextureMode(g_scenery);
  ClearBackground(night);
  Painter{}.paint();
  EndTextureMode();
  SetTextureFilter(g_scenery.texture, TEXTURE_FILTER_POINT);
  g_loaded = true;
}

void unload() {
  if (g_loaded) {
    UnloadRenderTexture(g_scenery);
    g_loaded = false;
  }
}

void draw(float time_sec, float dim_alpha) {
  if (!g_loaded) {
    return;
  }
  const float w = static_cast<float>(GetScreenWidth());
  const float h = static_cast<float>(GetScreenHeight());

  DrawTexturePro(g_scenery.texture, {0.0f, 0.0f, 640.0f, -400.0f},
                 {0.0f, 0.0f, w, h}, {0.0f, 0.0f}, 0.0f, WHITE);

  const float span_x = w + 70.0f;
  const float span_y = h + 35.0f;
  for (int i = 0; i < 70; ++i) {
    float y = std::fmod(i * 131.f + time_sec * (15 + i % 17), span_y) - 20.f;
    float x = std::fmod(i * 347.f + span_x - std::fmod(time_sec * 24.f, span_x) +
                            25.f * std::sin(i + time_sec + y * .005f),
                        span_x);
    float r = 2.f + static_cast<float>(i % 6);
    DrawRectanglePro({x, y, r * 1.6f, r * .75f}, {r, r * .4f},
                     time_sec * 62.f + i * 77.f,
                     Fade(i % 2 ? rose : paper, x < w * 0.4f ? .22f : .72f));
  }

  if (dim_alpha > 0.0f) {
    DrawRectangle(0, 0, static_cast<int>(w), static_cast<int>(h),
                  Fade(Color{16, 15, 37, 255}, dim_alpha));
  }
}

} // namespace game_bg
