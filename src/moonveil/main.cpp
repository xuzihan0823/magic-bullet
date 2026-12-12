#include "audio.h"
#include "view.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace moon {
namespace {
namespace fs = std::filesystem;
fs::path scorePath() {
#ifdef _WIN32
    const char *root = std::getenv("LOCALAPPDATA");
#elif defined(__APPLE__)
    const char *root = std::getenv("HOME");
    if (root) return fs::path(root) / "Library/Application Support/Moonveil/best.txt";
#else
    const char *root = std::getenv("HOME");
    if (root) return fs::path(root) / ".local/share/moonveil/best.txt";
#endif
    return root ? fs::path(root) / "Moonveil/best.txt" : fs::path{};
}

void locateAssets() {
    const fs::path bin = GetApplicationDirectory();
    for (const auto &dir : {bin / "../Resources", bin}) {
        if (fs::exists(dir / "assets/enemies.png")) {
            fs::current_path(dir);
            return;
        }
    }
}

struct Session {
    UI ui;
    Run run;
    float pending = 0;
    bool burst = false;
    std::mt19937 seeds{std::random_device{}()};

    Session() {
        std::ifstream(scorePath()) >> ui.best;
    }

    void start() {
        pending = 0;
        burst = false;
        run.start(run.hero, run.difficulty, seeds());
    }

    void battle(float dt) {
        if (!IsWindowFocused() || IsKeyPressed(KEY_ESCAPE) ||
            (ui.over(layout::pause) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
            run.pause();
            burst = false;
            return;
        }
        float x = (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) - (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
        float y = (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) - (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
        bool focus = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        burst |= IsKeyPressed(KEY_SPACE);
        constexpr float step = 1.f / 120;
        pending += dt;
        while (pending >= step && run.screen == Screen::Battle) {
            run.tick(step, {{x, y}, focus, burst});
            pending -= step;
            burst = false;
        }
        if (run.screen == Screen::Blessing) ui.selection = 0;
        if (run.screen == Screen::Death || run.screen == Screen::Victory) {
            if (run.score > ui.best) {
                ui.best = run.score;
                auto path = scorePath();
                std::error_code ec;
                if (!path.empty()) {
                    fs::create_directories(path.parent_path(), ec);
                    if (!ec) std::ofstream(path) << ui.best;
                }
            }
        }
    }

    bool update(float dt) {
        ui.clock += dt;
        ui.notice -= dt;
        auto click = [&](Rectangle r) { return ui.over(r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT); };
        auto key = [](int code) { return IsKeyPressed(code); };
        bool enter = key(KEY_ENTER) || key(KEY_KP_ENTER);
        bool esc = key(KEY_ESCAPE);
        bool left = key(KEY_A) || key(KEY_LEFT);
        bool right = key(KEY_D) || key(KEY_RIGHT);
        if (key(KEY_F)) ToggleBorderlessWindowed();
        if (key(KEY_M) || (run.screen == Screen::Title && click(layout::mute))) ui.quiet = !ui.quiet;
        switch (run.screen) {
            case Screen::Title:
                if (esc || click(layout::quit)) return false;
                if (left || right) run.hero = 1 - run.hero;
                if (key(KEY_W) || key(KEY_UP)) run.difficulty = (run.difficulty + 2) % 3;
                if (key(KEY_S) || key(KEY_DOWN)) run.difficulty = (run.difficulty + 1) % 3;
                for (int i = 0; i < 2; ++i) if (click(layout::character(i))) run.hero = i;
                for (int i = 0; i < 3; ++i) if (click(layout::mode(i))) run.difficulty = i;
                if (click(layout::guide) || key(KEY_H)) run.screen = Screen::Guide;
                else if (click(layout::start) || enter || key(KEY_SPACE)) start();
                break;
            case Screen::Guide:
                if (esc || enter || key(KEY_H) || click(layout::back)) run.screen = Screen::Title;
                break;
            case Screen::Battle:
                battle(dt);
                break;
            case Screen::Blessing:
                if (left || right) ui.selection = (ui.selection + (right ? 1 : 2)) % 3;
                for (int i = 0; i < 3; ++i) {
                    if (ui.over(layout::pick(i)) && Vector2LengthSqr(GetMouseDelta()) > 0) ui.selection = i;
                    if (click(layout::pick(i)) || key(KEY_ONE + i)) run.choose(i);
                }
                if (enter) run.choose(ui.selection);
                break;
            case Screen::Shop: {
                auto warn = [&](const char *s) { ui.message = s; ui.notice = 1.4f; };
                constexpr int lockKeys[] = {KEY_Z, KEY_X, KEY_C, KEY_V};
                for (int i = 0; i < 4; ++i) {
                    if (key(lockKeys[i]) || (ui.over(layout::offer(i)) && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)))
                        run.lock(i);
                    if (click(layout::offer(i)) || key(KEY_ONE + i)) {
                        if (run.offers[i].sold) warn("已购入");
                        else if (!run.buy(i)) warn(run.offers[i].price > run.player.coins ? "灵晶不足" : "生命已满");
                        else ui.notice = 0;
                    }
                }
                if (click(layout::refresh) || key(KEY_R)) {
                    if (!run.reroll()) warn(run.player.coins < run.rerollPrice() ? "灵晶不足" : "商品均已锁定");
                    else ui.notice = 0;
                }
                if (click(layout::next) || enter) run.depart();
                break;
            }
            case Screen::Pause:
                if (esc || enter || click(layout::resume)) run.pause();
                else if (key(KEY_Q) || click(layout::home)) run.screen = Screen::Title;
                break;
            case Screen::Victory:
            case Screen::Death:
                if (enter || click(layout::resume)) start();
                else if (esc || click(layout::home)) run.screen = Screen::Title;
                break;
        }
        return true;
    }
};

void play(bool smokeTest) {
    locateAssets();
    View view;
    Audio audio;
    Session session;
    RenderTexture2D canvas = LoadRenderTexture(width, height);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_BILINEAR);
    if (smokeTest) session.start();
    int frames = 0;
    while (!WindowShouldClose()) {
        const float dt = std::min(.075f, GetFrameTime());
        float scale = std::min(GetScreenWidth() / float(width), GetScreenHeight() / float(height));
        if (scale <= 0) scale = 1;
        Vector2 offset{(GetScreenWidth() - width * scale) * .5f, (GetScreenHeight() - height * scale) * .5f};
        session.ui.mouse = (GetMousePosition() - offset) / scale;
        if (smokeTest) {
            if (frames == 3) break;
            for (int i = 0; i < 120; ++i) session.run.tick(1.f / 120, {});
            ++frames;
        } else if (!session.update(dt)) break;
        audio.update(session.run, dt, smokeTest || session.ui.quiet || !IsWindowFocused() || session.run.screen == Screen::Pause);
        BeginTextureMode(canvas);
        ClearBackground(ink);
        view.draw(session.run, session.ui);
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(canvas.texture, {0, 0, width, -height},
                       {offset.x, offset.y, width * scale, height * scale}, {}, 0, WHITE);
        EndDrawing();
    }
    UnloadRenderTexture(canvas);
}
}
} // namespace moon

int main(int argc, char **argv) {
    const bool smokeTest = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_VSYNC_HINT |
                   (smokeTest ? FLAG_WINDOW_HIDDEN : 0));
    InitWindow(1152, 720, "月隐花阵  /  Moonveil");
    if (!IsWindowReady()) return 1;
    SetWindowMinSize(800, 500);
    SetExitKey(KEY_NULL);
    SetTargetFPS(120);
    try {
        moon::play(smokeTest);
    } catch (const std::exception &e) {
        TraceLog(LOG_ERROR, "%s", e.what());
        CloseWindow();
        return 1;
    }
    CloseWindow();
    return 0;
}
