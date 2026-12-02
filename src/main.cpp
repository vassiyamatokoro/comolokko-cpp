#include "Grid.hpp"
#include "LevelGenerator.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <memory>
#include <fstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <raylib.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

using json = nlohmann::json;

int main() {
    try {
        std::ifstream logCfgFile("config/logger_config.json");
        if (!logCfgFile.is_open()) {
            std::cerr << "Hata: config/logger_config.json acilamadi!\n";
            return 1;
        }
        json logCfg = json::parse(logCfgFile);

        const std::string loggerName = logCfg.at("logger_name").get<std::string>();
        const std::string logFile = logCfg.at("log_file").get<std::string>();
        const std::string logPattern = logCfg.at("log_pattern").get<std::string>();

        auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        auto fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFile, true);
        std::vector<spdlog::sink_ptr> sinks{consoleSink, fileSink};

        auto logger = std::make_shared<spdlog::logger>(loggerName, sinks.begin(), sinks.end());
        logger->set_pattern(logPattern);
        spdlog::set_default_logger(logger);

        spdlog::info("Log sistemi baslatildi.");

        std::ifstream gameCfgFile("config/game_config.json");
        if (!gameCfgFile.is_open()) {
            spdlog::error("config/game_config.json acilamadi!");
            return 1;
        }
        json gameCfg = json::parse(gameCfgFile);

        const int screenWidth = gameCfg.at("window").at("width").get<int>();
        const int screenHeight = gameCfg.at("window").at("height").get<int>();
        const std::string windowTitle = gameCfg.at("window").at("title").get<std::string>();
        const int targetFps = gameCfg.at("window").at("target_fps").get<int>();

        const Color bgColor{
            gameCfg.at("colors").at("background_r").get<unsigned char>(),
            gameCfg.at("colors").at("background_g").get<unsigned char>(),
            gameCfg.at("colors").at("background_b").get<unsigned char>(),
            gameCfg.at("colors").at("background_a").get<unsigned char>()
        };

        GridConfig gridCfg;
        gridCfg.rows = gameCfg.at("grid").at("rows").get<int>();
        gridCfg.cols = gameCfg.at("grid").at("cols").get<int>();
        gridCfg.cellSize = gameCfg.at("grid").at("cell_size").get<int>();
        gridCfg.padding = gameCfg.at("grid").at("padding").get<int>();
        gridCfg.offsetX = gameCfg.at("grid").at("offset_x").get<int>();
        gridCfg.offsetY = gameCfg.at("grid").at("offset_y").get<int>();
        gridCfg.cellColor = Color{
            gameCfg.at("colors").at("grid_cell_r").get<unsigned char>(),
            gameCfg.at("colors").at("grid_cell_g").get<unsigned char>(),
            gameCfg.at("colors").at("grid_cell_b").get<unsigned char>(),
            gameCfg.at("colors").at("grid_cell_a").get<unsigned char>()
        };
        gridCfg.borderColor = Color{
            gameCfg.at("colors").at("grid_border_r").get<unsigned char>(),
            gameCfg.at("colors").at("grid_border_g").get<unsigned char>(),
            gameCfg.at("colors").at("grid_border_b").get<unsigned char>(),
            gameCfg.at("colors").at("grid_border_a").get<unsigned char>()
        };

        const int textX = gameCfg.at("ui").at("text_pos_x").get<int>();
        const int textY = gameCfg.at("ui").at("text_pos_y").get<int>();
        const int fontSize = gameCfg.at("ui").at("font_size").get<int>();

        constexpr int kTotalLevels = 200;
        enum class ScreenState { MENU, LEVELS, PLAYING };
        ScreenState screenState = ScreenState::MENU;
        int unlockedLevel = 1;
        int levelPage = 0;
        const std::string saveFile = "save_progress.txt";
        int currentLevel = 1;
        auto saveProgress = [&]() {
            std::ofstream out(saveFile);
            if (out.is_open()) out << unlockedLevel << " " << currentLevel << "\n";
        };
        {
            std::ifstream in(saveFile);
            int su = 1, sc = 1;
            if (in >> su >> sc) {
                if (su >= 1 && su <= kTotalLevels) unlockedLevel = su;
                currentLevel = (sc >= 1 && sc <= unlockedLevel) ? sc : unlockedLevel;
            }
            saveProgress();
        }
        LevelData levelData = LevelGenerator::generateLevel(currentLevel);

        auto grid = std::make_unique<Grid>(gridCfg);

        InitWindow(screenWidth, screenHeight, windowTitle.c_str());
        Texture2D canMamaTex = LoadTexture("assets/can_mama.png");
        SetTextureFilter(canMamaTex, TEXTURE_FILTER_BILINEAR);
        InitAudioDevice();
        SetTargetFPS(targetFps);
        spdlog::info("Raylib penceresi acildi ({}x{}).", screenWidth, screenHeight);

        grid->loadCatTexture("assets/cat.png");
        grid->loadAngryCatTexture("assets/angry_cat.png");
        grid->loadLevel(levelData);
        grid->loadSounds("assets/meow_sweet_1.wav", "assets/meow_sweet_2.wav", "assets/meow_sweet_3.wav", "assets/meow_angry.wav", "assets/level_start.wav");

        while (!WindowShouldClose()) {
            if (screenState == ScreenState::PLAYING && IsKeyPressed(KEY_ESCAPE)) { screenState = ScreenState::MENU; continue; }
            if (screenState == ScreenState::MENU) {
                Vector2 mp = GetMousePosition();
                int btnW = 260, btnH = 56, btnX = screenWidth / 2 - btnW / 2;
                int playY = screenHeight / 2 - 40, levelsY = screenHeight / 2 + 34;
                bool hp = CheckCollisionPointRec(mp, { (float)btnX, (float)playY, (float)btnW, (float)btnH });
                bool hl = CheckCollisionPointRec(mp, { (float)btnX, (float)levelsY, (float)btnW, (float)btnH });
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (hp) { levelData = LevelGenerator::generateLevel(currentLevel); grid->loadLevel(levelData); screenState = ScreenState::PLAYING; }
                    else if (hl) { levelPage = (currentLevel - 1) / 50; screenState = ScreenState::LEVELS; }
                }
                BeginDrawing(); ClearBackground(bgColor);
                const char* title = "Zemzem'i Bul";
                DrawText(title, screenWidth / 2 - MeasureText(title, 48) / 2, screenHeight / 2 - 140, 48, MAROON);
                std::string pl = "Oyna (Bolum " + std::to_string(currentLevel) + ")";
                DrawRectangle(btnX, playY, btnW, btnH, hp ? DARKGREEN : GREEN);
                DrawRectangleLines(btnX, playY, btnW, btnH, DARKGRAY);
                DrawText(pl.c_str(), btnX + btnW / 2 - MeasureText(pl.c_str(), 22) / 2, playY + 17, 22, WHITE);
                const char* ll = "Bolumler (1-200)";
                DrawRectangle(btnX, levelsY, btnW, btnH, hl ? DARKBLUE : BLUE);
                DrawRectangleLines(btnX, levelsY, btnW, btnH, DARKGRAY);
                DrawText(ll, btnX + btnW / 2 - MeasureText(ll, 22) / 2, levelsY + 17, 22, WHITE);
                EndDrawing(); continue;
            }
            if (screenState == ScreenState::LEVELS) {
                Vector2 mp = GetMousePosition();
                int totalPages = (kTotalLevels + 49) / 50;
                int startLvl = levelPage * 50 + 1, endLvl = std::min(kTotalLevels, startLvl + 49);
                int cols = 10, cellW = 74, cellH = 44, gapX = 10, gapY = 10;
                int gridW = cols * cellW + (cols - 1) * gapX, startX = screenWidth / 2 - gridW / 2, startY = 120;
                int backW = 140, backH = 44, backX = screenWidth / 2 - backW / 2, backY = screenHeight - 75;
                bool hb = CheckCollisionPointRec(mp, { (float)backX, (float)backY, (float)backW, (float)backH });
                int prevX = startX, prevY = startY + 5 * (cellH + gapY) + 16, navW = 150, navH = 38;
                int nextX = startX + gridW - navW, nextY = prevY;
                bool hpr = (levelPage > 0) && CheckCollisionPointRec(mp, { (float)prevX, (float)prevY, (float)navW, (float)navH });
                bool hn = (levelPage < totalPages - 1) && CheckCollisionPointRec(mp, { (float)nextX, (float)nextY, (float)navW, (float)navH });
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (hb) screenState = ScreenState::MENU;
                    else if (hpr) --levelPage;
                    else if (hn) ++levelPage;
                    else {
                        for (int lvl = startLvl; lvl <= endLvl; ++lvl) {
                            int idx = lvl - startLvl, r = idx / cols, c = idx % cols;
                            Rectangle box = { (float)(startX + c * (cellW + gapX)), (float)(startY + r * (cellH + gapY)), (float)cellW, (float)cellH };
                            if (CheckCollisionPointRec(mp, box) && lvl <= unlockedLevel) {
                                currentLevel = lvl; saveProgress();
                                levelData = LevelGenerator::generateLevel(currentLevel); grid->loadLevel(levelData);
                                screenState = ScreenState::PLAYING; break;
                            }
                        }
                    }
                }
                BeginDrawing(); ClearBackground(bgColor);
                std::string hdr = "Bolum Secimi (Acik: " + std::to_string(unlockedLevel) + " / " + std::to_string(kTotalLevels) + ")";
                DrawText(hdr.c_str(), screenWidth / 2 - MeasureText(hdr.c_str(), 28) / 2, 45, 28, MAROON);
                std::string pt = "Sayfa " + std::to_string(levelPage + 1) + " / " + std::to_string(totalPages);
                DrawText(pt.c_str(), screenWidth / 2 - MeasureText(pt.c_str(), 20) / 2, 85, 20, DARKGRAY);
                for (int lvl = startLvl; lvl <= endLvl; ++lvl) {
                    int idx = lvl - startLvl, r = idx / cols, c = idx % cols;
                    Rectangle box = { (float)(startX + c * (cellW + gapX)), (float)(startY + r * (cellH + gapY)), (float)cellW, (float)cellH };
                    bool u = (lvl <= unlockedLevel), cur = (lvl == currentLevel);
                    bool hv = u && CheckCollisionPointRec(mp, box);
                    Color fill = !u ? LIGHTGRAY : (hv ? DARKGREEN : (cur ? GOLD : SKYBLUE));
                    DrawRectangleRec(box, fill);
                    DrawRectangleLinesEx(box, 2.0f, u ? DARKGRAY : GRAY);
                    std::string lbl = u ? std::to_string(lvl) : (std::to_string(lvl) + "*");
                    DrawText(lbl.c_str(), (int)box.x + cellW / 2 - MeasureText(lbl.c_str(), 18) / 2, (int)box.y + 12, 18, u ? BLACK : DARKGRAY);
                }
                if (levelPage > 0) {
                    DrawRectangle(prevX, prevY, navW, navH, hpr ? DARKGRAY : LIGHTGRAY);
                    DrawRectangleLines(prevX, prevY, navW, navH, DARKGRAY);
                    DrawText("< Onceki", prevX + 28, prevY + 9, 18, BLACK);
                }
                if (levelPage < totalPages - 1) {
                    DrawRectangle(nextX, nextY, navW, navH, hn ? DARKGRAY : LIGHTGRAY);
                    DrawRectangleLines(nextX, nextY, navW, navH, DARKGRAY);
                    DrawText("Sonraki >", nextX + 28, nextY + 9, 18, BLACK);
                }
                DrawRectangle(backX, backY, backW, backH, hb ? MAROON : RED);
                DrawRectangleLines(backX, backY, backW, backH, DARKGRAY);
                DrawText("Geri", backX + backW / 2 - MeasureText("Geri", 22) / 2, backY + 11, 22, WHITE);
                EndDrawing(); continue;
            }
            const float dt = GetFrameTime();
            grid->update(dt);

            if (IsKeyPressed(KEY_R)) {
                grid->loadLevel(levelData);
            }
            if (IsKeyPressed(KEY_N) && currentLevel < kTotalLevels) {
                ++currentLevel;
                levelData = LevelGenerator::generateLevel(currentLevel); grid->loadLevel(levelData);
                grid->loadLevel(levelData);
            }
            if (IsKeyPressed(KEY_P) && currentLevel > 1) {
                --currentLevel;
                levelData = LevelGenerator::generateLevel(currentLevel); grid->loadLevel(levelData);
                grid->loadLevel(levelData);
            }

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                grid->handleClick(GetMousePosition(), MOUSE_BUTTON_LEFT);
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                grid->handleClick(GetMousePosition(), MOUSE_BUTTON_RIGHT);
            }

            if (grid->isSolved() && IsKeyPressed(KEY_ENTER)) {
                if (currentLevel < kTotalLevels && currentLevel + 1 > unlockedLevel) unlockedLevel = currentLevel + 1;
                saveProgress();
                if (currentLevel < kTotalLevels) {
                    ++currentLevel;
                    levelData = LevelGenerator::generateLevel(currentLevel); grid->loadLevel(levelData);
                    grid->loadLevel(levelData);
                }
            }

            BeginDrawing();
            ClearBackground(bgColor);
            if (screenState == ScreenState::PLAYING) {
                int exX = 20, exY = 20, exW = 185, exH = 38;
                Vector2 mp = GetMousePosition();
                bool hov = CheckCollisionPointRec(mp, { (float)exX, (float)exY, (float)exW, (float)exH });
                if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { screenState = ScreenState::MENU; EndDrawing(); continue; }
                DrawRectangle(exX, exY, exW, exH, hov ? MAROON : RED);
                DrawRectangleLines(exX, exY, exW, exH, DARKGRAY);
                DrawText("Menü'ye dön", exX + 14, exY + 10, 18, WHITE);
            }

            const int canTextY = grid->bottomY() + 18;
            const int fontSizeHud = 22;
            const int canStartX = screenWidth / 2 - 110;
            DrawText("Can:", canStartX, canTextY, fontSizeHud, MAROON);
            if (canMamaTex.id > 0) {
                const float h = 28.0f;
                const float w = (canMamaTex.height > 0) ? h * ((float)canMamaTex.width / (float)canMamaTex.height) : 22.0f;
                const float sx = (float)(canStartX + MeasureText("Can:", fontSizeHud) + 12);
                const float sy = (float)(canTextY - 3);
                const float gap = 8.0f;
                Rectangle src = { 0.0f, 0.0f, (float)canMamaTex.width, (float)canMamaTex.height };
                for (int i = 0; i < grid->lives(); ++i) {
                    Rectangle dst = { sx + i * (w + gap), sy, w, h };
                    DrawTexturePro(canMamaTex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
                }
            }


            DrawText("Sol Tik: X -> Kedi | Sag Tik: X Sil | R: Sifirla | P/N: Bolum",
                     textX, screenHeight - 36, 18, DARKGRAY);

            grid->draw();

            if (grid->isSolved()) {
                if (currentLevel < kTotalLevels && currentLevel + 1 > unlockedLevel) unlockedLevel = currentLevel + 1;
                saveProgress();
                const char* msg = (currentLevel < kTotalLevels)
                                      ? "Tebrikler! Sonraki bolum icin ENTER'a bas."
                                      : "Tebrikler! 200 bolumun tamamini bitirdin!";
                DrawRectangle(160, screenHeight / 2 - 36, screenWidth - 320, 72, Fade(DARKGREEN, 0.9f));
                DrawText(msg, 190, screenHeight / 2 - 12, 22, RAYWHITE);
            } else if (grid->isGameOver()) {
                DrawRectangle(160, screenHeight / 2 - 36, screenWidth - 320, 72, Fade(MAROON, 0.92f));
                DrawText("Canin bitti! Bolumu yeniden baslatmak icin R'ye bas.", 190, screenHeight / 2 - 12, 22, RAYWHITE);
            }

            EndDrawing();
        }

        grid->unloadCatTexture();
        grid->unloadAngryCatTexture();
        grid->unloadSounds();
        CloseAudioDevice();
        UnloadTexture(canMamaTex);
        CloseWindow();
        spdlog::info("Oyun penceresi guvenle kapatildi.");
    } catch (const std::exception& e) {
        std::cerr << "Kritik hata: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
