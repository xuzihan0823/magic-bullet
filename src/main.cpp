#include "Player.h"
#include "audio.h"
#include "background.h"
#include "boss_enemy.h"
#include "enemy_manager.h"
#include "game_font.h"
#include "menu.h"
#include "raylib.h"
#include "spell_manager.h"
#include "upgrade_menu.h"
#include "wave_manager.h"
#include <algorithm>
#include <memory>

enum class AppState { MENU, PLAYING, UPGRADE, GAME_OVER };

static void handle_collisions(SpellManager &sm, Player &player,
                              EnemyManager &em, float &contact_cooldown) {
  const Vector2 player_center = player.get_center_position();

  for (auto &spell : sm.spells) {
    if (!spell.alive) {
      continue;
    }

    const float spell_radius = std::min(spell.frame_rec.width * 0.4f, 14.0f);

    if (spell.from_player) {
      for (auto &enemy : em.enemies) {
        if (!enemy || !enemy->is_alive()) {
          continue;
        }
        if (std::find(spell.hit_targets.begin(), spell.hit_targets.end(),
                      enemy.get()) != spell.hit_targets.end()) {
          continue;
        }
        if (CheckCollisionCircles(spell.position, spell_radius,
                                  enemy->get_center_position(),
                                  enemy->get_hit_radius())) {
          const int dmg = spell.damage > 0 ? spell.damage : player.stats.damage;
          enemy->take_damage(dmg);
          if (!enemy->is_alive()) {
            game_audio::play(game_audio::Sfx::EnemyKill);
          } else {
            game_audio::play(game_audio::Sfx::EnemyHit);
          }
          if (spell.pierce > 0) {
            --spell.pierce;
            spell.hit_targets.push_back(enemy.get());
          } else {
            spell.alive = false;
            break;
          }
        }
      }
    } else {
      if (CheckCollisionCircles(spell.position, spell_radius, player_center,
                                PLAYER_HIT_RADIUS)) {
        player.take_damage(1);
        game_audio::play(game_audio::Sfx::PlayerHit);
        if (!spell.persist_offscreen) {
          spell.alive = false;
        }
      }
    }
  }

  // 敌人本体碰撞检测（仅对有碰撞体积的敌人如 enemy2 / boss 生效，带无敌冷却）
  if (contact_cooldown > 0.0f) {
    contact_cooldown -= GetFrameTime();
  } else {
    for (const auto &enemy : em.enemies) {
      if (!enemy || !enemy->is_alive() ||
          enemy->get_body_collision_radius() <= 0.0f ||
          enemy->get_contact_damage() <= 0) {
        continue;
      }
      if (CheckCollisionCircles(player_center, PLAYER_HIT_RADIUS,
                                enemy->get_center_position(),
                                enemy->get_body_collision_radius())) {
        player.take_damage(enemy->get_contact_damage());
        game_audio::play(game_audio::Sfx::PlayerHit);
        contact_cooldown = 1.0f;
        break;
      }
    }
  }

  // 当帧立刻清掉命中的子弹，避免多画一帧
  std::erase_if(sm.spells, [](const Spell &s) { return !s.alive; });
}

int main() {
  constexpr int screenWidth = 960;
  constexpr int screenHeight = 720;

  InitWindow(screenWidth, screenHeight, "Magic Shooting Game");
  SetTargetFPS(120);
  SetExitKey(KEY_NULL); // 避免按 ESC 直接关窗口，方便战斗中返回菜单
  game_font::load();
  game_bg::load();
  game_audio::load();

  {
    AppState state = AppState::MENU;
    bool shouldExit = false;
    bool player_won = false;
    float contact_cooldown = 0.0f;
    Menu menu;
    UpgradeMenu upgradeMenu;

    // 声明顺序：先 spellManager，后 player 和
    // enemyManager（离开作用域时会自动逆序析构）
    std::unique_ptr<SpellManager> spellManager;
    std::unique_ptr<Player> player;
    std::unique_ptr<EnemyManager> enemyManager;
    std::unique_ptr<WaveManager> waveManager;

    while (!WindowShouldClose() && !shouldExit) {
      if (IsKeyPressed(KEY_M)) {
        game_audio::toggle_mute();
      }
      const bool is_boss_level =
          waveManager &&
          waveManager->get_current_wave() >= waveManager->get_total_waves();
      game_audio::update_bgm(GetFrameTime(), state == AppState::PLAYING,
                             is_boss_level);

      // 1. 更新逻辑
      if (state == AppState::MENU) {
        MenuAction action = menu.update();
        if (action == MenuAction::START_GAME) {
          game_audio::play(game_audio::Sfx::Click);
          // 先释放上一局（如果有），再按新顺序重建
          waveManager.reset();
          enemyManager.reset();
          player.reset();
          contact_cooldown = 0.0f;
          spellManager = std::make_unique<SpellManager>();
          player = std::make_unique<Player>(*spellManager);
          enemyManager = std::make_unique<EnemyManager>(*spellManager);
          waveManager = std::make_unique<WaveManager>(*enemyManager);

          const Vector2 player_pos = player->get_center_position();
          waveManager->start_wave(1, player_pos);

          state = AppState::PLAYING;
        } else if (action == MenuAction::EXIT_GAME) {
          shouldExit = true;
        }
      } else if (state == AppState::PLAYING) {
        if (IsKeyPressed(KEY_ESCAPE)) {
          state = AppState::MENU;
        } else {
          const Vector2 player_pos = player->get_center_position();
          waveManager->update(player_pos, GetFrameTime());
          player->update(enemyManager->get_nearest_enemy_pos(player_pos));
          enemyManager->update(player_pos);
          spellManager->update(
              [&enemyManager](Vector2 from_pos) {
                return enemyManager->get_nearest_enemy_pos(from_pos);
              },
              player_pos);
          handle_collisions(*spellManager, *player, *enemyManager,
                            contact_cooldown);

          if (!player->is_alive()) {
            player_won = false;
            game_audio::play(game_audio::Sfx::Lose);
            state = AppState::GAME_OVER;
          } else if (waveManager->is_wave_finished()) {
            if (waveManager->has_next_wave()) {
              enemyManager->clear();
              spellManager->spells.clear();
              player->hp = player->max_hp;
              contact_cooldown = 0.0f;
              upgradeMenu.open();
              game_audio::play(game_audio::Sfx::Upgrade);
              state = AppState::UPGRADE;
            } else {
              player_won = true;
              game_audio::play(game_audio::Sfx::Win);
              state = AppState::GAME_OVER;
            }
          }
        }
      } else if (state == AppState::UPGRADE) {
        if (upgradeMenu.update(*player)) {
          player->hp = player->max_hp;
          player->shoot_timer = 0.0f;
          contact_cooldown = 0.0f;
          game_audio::play(game_audio::Sfx::Click);
          waveManager->start_wave(waveManager->get_current_wave() + 1,
                                  player->get_center_position());
          state = AppState::PLAYING;
        }
      } else if (state == AppState::GAME_OVER) {
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
            IsKeyPressed(KEY_ESCAPE)) {
          state = AppState::MENU;
        }
      }

      // 2. 绘制画面
      BeginDrawing();
      ClearBackground({15, 18, 32, 255});
      const float bg_dim = (state == AppState::MENU)      ? 0.15f
                           : (state == AppState::PLAYING) ? 0.55f
                                                          : 0.65f;
      game_bg::draw(static_cast<float>(GetTime()), bg_dim);

      if (state == AppState::MENU) {
        menu.draw();
      } else if (state == AppState::PLAYING) {
        enemyManager->draw();
        spellManager->draw();
        player->draw();
        waveManager->draw();
        DrawFPS(10, 10);
      } else if (state == AppState::UPGRADE) {
        upgradeMenu.draw(*player, waveManager->get_current_wave());
      } else if (state == AppState::GAME_OVER) {
        const char *title = player_won ? "YOU WIN!" : "GAME OVER";
        Color title_color = player_won ? GOLD : RED;
        game_font::draw_title_centered(title, screenWidth * 0.5f, 275.0f, 60.0f,
                                       title_color);

        const char *hint = "Press ENTER or ESC to return to menu";
        game_font::draw_ui_centered(hint, screenWidth * 0.5f, 370.0f, 22.0f,
                                    RAYWHITE);
      }

      EndDrawing();
    }
  }

  game_audio::unload();
  game_bg::unload();
  game_font::unload();
  CloseWindow();
  return 0;
}