// Bu dosya oyunun giris noktasi (main) olup log ve JSON ayarlarini yukler,
// arka plan is parcacigini yonetir, ekran durumlarini (MENU, LEVELS, PLAYING)
// cizer ve kapanista kaynaklari temizler.
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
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
        // logger_config.json okuyup konsol ve dosyaya yazan spdlog sistemini ayarla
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

    // Belirli araliklarla calisan arka plan is parcacigi (thread) icin durum degiskenleri
    std::mutex stateMutex;
    std::atomic<bool> bgWorkerRunning{true};
    int bgHeartbeatCount = 0;
    std::string bgLastEvent = "baslatildi";

    const int pollIntervalSec = []() -> int {
        std::ifstream f("config/game_config.json");
        if (!f.is_open()) return 5;
        try {
            json j = json::parse(f);
            return j.value("background_worker", json::object()).value("poll_interval_seconds", 5);
        } catch (...) {
            return 5;
        }
    }();
    std::thread bgWorker([&bgWorkerRunning, &stateMutex, &bgHeartbeatCount, &bgLastEvent, pollIntervalSec]() {
        while (bgWorkerRunning.load()) {
            for (int elapsed = 0; elapsed < pollIntervalSec && bgWorkerRunning.load(); ++elapsed) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            if (!bgWorkerRunning.load()) break;
            std::lock_guard<std::mutex> lock(stateMutex);
            ++bgHeartbeatCount;
            bgLastEvent = "aktif_kontrol_" + std::to_string(bgHeartbeatCount);
            spdlog::debug("Arka plan kontrolu #{}: {}", bgHeartbeatCount, bgLastEvent);
        }
    });

        // Pencere, renkler, izgara ve arayuz (UI) ayarlarini game_config.json dosyasindan cek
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

        // Acik bolum ve mevcut bolum bilgisini save_progress.txt dosyasindan yukle/kaydet
        constexpr int kTotalLevels = 200;
        enum class ScreenState { MENU, LEVELS, PLAYING };
        ScreenState screenState = ScreenState::MENU;
        int unlockedLevel = 1;
        int levelPage = 0;
        bool showRulesModal = false;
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

        // Pencereyi, ses cihazini ve kedi/mama gorsellerini baslat
        InitWindow(screenWidth, screenHeight, windowTitle.c_str());
        Texture2D canMamaTex = LoadTexture("assets/can_mama.png");
        Texture2D ruleCatTex = LoadTexture("assets/cat.png");
        SetTextureFilter(canMamaTex, TEXTURE_FILTER_BILINEAR);
        InitAudioDevice();
        SetTargetFPS(targetFps);
        spdlog::info("Raylib penceresi acildi ({}x{}).", screenWidth, screenHeight);

        grid->loadCatTexture("assets/cat.png");
        grid->loadAngryCatTexture("assets/angry_cat.png");
        grid->loadLevel(levelData);
        grid->loadSounds("assets/meow_sweet_1.wav", "assets/meow_sweet_2.wav", "assets/meow_sweet_3.wav", "assets/meow_angry.wav");

        // Aktif ekrana (MENU, LEVELS veya PLAYING) gore girdi alip sahneyi cizen ana dongu
        while (!WindowShouldClose()) {
            if (screenState == ScreenState::PLAYING && IsKeyPressed(KEY_ESCAPE)) { screenState = ScreenState::MENU; continue; }

            // Ana menu ekrani: Oyna ve Bolumler butonlari
            if (screenState == ScreenState::MENU) {
                Vector2 mp = GetMousePosition();
                const auto& uiCfg = gameCfg.value("ui", json::object());
                int btnW = uiCfg.value("menu_button_width", 260), btnH = uiCfg.value("menu_button_height", 56), btnX = screenWidth / 2 - btnW / 2;
                int playY = screenHeight / 2 + uiCfg.value("play_offset_y", -40), levelsY = screenHeight / 2 + uiCfg.value("levels_offset_y", 34);
                bool hp = CheckCollisionPointRec(mp, { (float)btnX, (float)playY, (float)btnW, (float)btnH });
                bool hl = CheckCollisionPointRec(mp, { (float)btnX, (float)levelsY, (float)btnW, (float)btnH });
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (hp) { levelData = LevelGenerator::generateLevel(currentLevel); grid->loadLevel(levelData); screenState = ScreenState::PLAYING; showRulesModal = true; }
                    else if (hl) { levelPage = (currentLevel - 1) / 50; screenState = ScreenState::LEVELS; }
                }
                BeginDrawing(); ClearBackground(bgColor);
                const char* title = "Zemzem'i Bul";
                DrawText(title, screenWidth / 2 - MeasureText(title, 48) / 2, screenHeight / 2 - 140, 48, MAROON);
                std::string pl = "Oyna (Bolum " + std::to_string(currentLevel) + ")";
                DrawRectangle(btnX, playY, btnW, btnH, hp ? DARKGREEN : GREEN);
                DrawRectangleLines(btnX, playY, btnW, btnH, DARKGRAY);
                const int btnFont = gameCfg.value("ui", json::object()).value("button_font_size", 22);
                const int menuTextOffY = gameCfg.value("ui", json::object()).value("menu_text_offset_y", 17);
                DrawText(pl.c_str(), btnX + btnW / 2 - MeasureText(pl.c_str(), btnFont) / 2, playY + menuTextOffY, btnFont, WHITE);
                const char* ll = "Bolumler (1-200)";
                DrawRectangle(btnX, levelsY, btnW, btnH, hl ? DARKBLUE : BLUE);
                DrawRectangleLines(btnX, levelsY, btnW, btnH, DARKGRAY);
                DrawText(ll, btnX + btnW / 2 - MeasureText(ll, btnFont) / 2, levelsY + menuTextOffY, btnFont, WHITE);
                EndDrawing(); continue;
            }

            // 1-200 arasi bolum secim ekrani ve 50'serli sayfalama
            if (screenState == ScreenState::LEVELS) {
                Vector2 mp = GetMousePosition();
                int totalPages = (kTotalLevels + 49) / 50;
                int startLvl = levelPage * 50 + 1, endLvl = std::min(kTotalLevels, startLvl + 49);
                const auto& lgCfg = gameCfg.value("level_grid", json::object());
                int cols = lgCfg.value("cols", 10), cellW = lgCfg.value("cell_width", 74), cellH = lgCfg.value("cell_height", 44), gapX = lgCfg.value("gap_x", 10), gapY = lgCfg.value("gap_y", 10);
                int gridW = cols * cellW + (cols - 1) * gapX, startX = screenWidth / 2 - gridW / 2, startY = lgCfg.value("start_y", 120);
                int backW = gameCfg.value("ui", json::object()).value("back_button_width", 140), backH = gameCfg.value("ui", json::object()).value("back_button_height", 44), backX = screenWidth / 2 - backW / 2, backY = screenHeight + gameCfg.value("ui", json::object()).value("back_offset_y", -75);
                bool hb = CheckCollisionPointRec(mp, { (float)backX, (float)backY, (float)backW, (float)backH });
                int navW = gameCfg.value("ui", json::object()).value("nav_button_width", 150), navH = gameCfg.value("ui", json::object()).value("nav_button_height", 38);
                int prevX = startX, prevY = startY + lgCfg.value("nav_row_multiplier", 5) * (cellH + gapY) + lgCfg.value("nav_offset_y", 16);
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
                                screenState = ScreenState::PLAYING; showRulesModal = true; break;
                            }
                        }
                    }
                }
                BeginDrawing(); ClearBackground(bgColor);
                std::string hdr = "Bolum Secimi (Acik: " + std::to_string(unlockedLevel) + " / " + std::to_string(kTotalLevels) + ")";
                DrawText(hdr.c_str(), screenWidth / 2 - MeasureText(hdr.c_str(), 28) / 2, 45, 28, MAROON);
                std::string pt = "Sayfa " + std::to_string(levelPage + 1) + " / " + std::to_string(totalPages);
                const int pageTitleFont = gameCfg.value("ui", json::object()).value("page_title_font_size", 20);
                const int pageTitleY = gameCfg.value("ui", json::object()).value("page_title_y", 85);
                DrawText(pt.c_str(), screenWidth / 2 - MeasureText(pt.c_str(), pageTitleFont) / 2, pageTitleY, pageTitleFont, DARKGRAY);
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
                const int backFont = gameCfg.value("ui", json::object()).value("button_font_size", 22);
                const int backTextOffY = gameCfg.value("ui", json::object()).value("back_text_offset_y", 11);
                DrawText("Geri", backX + backW / 2 - MeasureText("Geri", backFont) / 2, backY + backTextOffY, backFont, WHITE);
                EndDrawing(); continue;
            }

            // Oyun ici: kisayollar (R/N/P/ENTER), fare tiklamalari ve sahne cizimi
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

            if (!showRulesModal && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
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

            // Kalan can sayisini mama ikonlariyla goster
            const int canTextY = textY + 34;
            const int fontSizeHud = gameCfg.value("ui", json::object()).value("hud_font_size", 22);
            DrawText("Can:", textX + 40, canTextY, fontSizeHud, MAROON);
            if (canMamaTex.id > 0) {
                const float h = 28.0f;
                const float w = (canMamaTex.height > 0) ? h * ((float)canMamaTex.width / (float)canMamaTex.height) : 22.0f;
                const float sx = (float)(textX + 40 + MeasureText("Can:", fontSizeHud) + 12);
                const float sy = (float)(canTextY - 3);
                const float gap = 8.0f;
                Rectangle src = { 0.0f, 0.0f, (float)canMamaTex.width, (float)canMamaTex.height };
                for (int i = 0; i < grid->lives(); ++i) {
                    Rectangle dst = { sx + i * (w + gap), sy, w, h };
                    DrawTexturePro(canMamaTex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
                }
            }


            DrawText("Sol Tik: X -> Kedi | Sag Tik: X Sil | R: Sifirla | P/N: Bolum",
                     textX, screenHeight + gameCfg.value("ui", json::object()).value("footer_offset_y", -36), gameCfg.value("ui", json::object()).value("footer_font_size", 18), DARKGRAY);

            grid->draw();

            // Bolum tamamlanma veya can bitme mesajlari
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

            // Bolum basinda acilan 3 kurali gosteren pencere (modal)
            if (screenState == ScreenState::PLAYING && showRulesModal) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.55f));

            const auto& modalCfg = gameCfg.at("modal");
            const int modalW = modalCfg.at("width").get<int>();
            const int modalH = modalCfg.at("height").get<int>();
            const int modalX = screenWidth / 2 - modalW / 2;
            const int modalY = screenHeight / 2 - modalH / 2;

            DrawRectangle(modalX, modalY, modalW, modalH, RAYWHITE);
            DrawRectangleLinesEx({ (float)modalX, (float)modalY, (float)modalW, (float)modalH }, 3.0f, MAROON);

            const char* title = "Bolum Kurallari";
            DrawText(title, modalX + modalW / 2 - MeasureText(title, 28) / 2, modalY + 22, 28, MAROON);

            const int cardGap = modalCfg.at("card_gap").get<int>();
            const int sidePad = modalCfg.at("side_pad").get<int>();
            const int cardW = (modalW - sidePad * 2 - cardGap * 2) / 3;
            const int cardH = modalCfg.at("card_height").get<int>();
            const int cardY = modalY + 72;

                auto drawCatMark = [&](float cx, float cy, float size) {
                    if (ruleCatTex.id > 0) {
                        const float drawSize = size * 0.85f;
                        const Rectangle src{
                            0.0f,
                            0.0f,
                            static_cast<float>(ruleCatTex.width),
                            static_cast<float>(ruleCatTex.height)
                        };
                        const Rectangle dst{
                            cx - drawSize * 0.5f,
                            cy - drawSize * 0.5f,
                            drawSize,
                            drawSize
                        };
                        DrawTexturePro(ruleCatTex, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
                    } else {
                        DrawCircle(static_cast<int>(cx), static_cast<int>(cy), size * 0.38f, ORANGE);
                        DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), size * 0.38f, MAROON);
                    }
                };

            for (int i = 0; i < 3; ++i) {
                const int cx = modalX + sidePad + i * (cardW + cardGap);
                Rectangle cardRect = { (float)cx, (float)cardY, (float)cardW, (float)cardH };
                DrawRectangleRec(cardRect, Color{ 250, 246, 238, 255 });
                DrawRectangleLinesEx(cardRect, 2.0f, DARKGRAY);

                const int centerY = cardY + 76;
                const float cellS = 34.0f;

                if (i == 0) {
                    const float startX = cx + cardW * 0.5f - cellS * 0.5f;
                    const float startY = centerY - (cellS * 1.5f + 4.0f);
                    for (int r = 0; r < 3; ++r) {
                        Rectangle rCell = { startX, startY + r * (cellS + 4.0f), cellS, cellS };
                        DrawRectangleRec(rCell, Color{ 214, 232, 245, 255 });
                        DrawRectangleLinesEx(rCell, 1.5f, DARKGRAY);
                    }
                    drawCatMark(startX + cellS * 0.5f, startY + cellS + 4.0f + cellS * 0.5f, 26.0f);

                    const char* lbl = "Her sutunda 1 kedi";
                    DrawText(lbl, cx + cardW / 2 - MeasureText(lbl, 17) / 2, cardY + cardH - 34, 17, DARKGRAY);
                } else if (i == 1) {
                    const float startX = cx + cardW * 0.5f - (cellS * 1.5f + 4.0f);
                    const float startY = centerY - cellS * 0.5f;
                    for (int c = 0; c < 3; ++c) {
                        Rectangle rCell = { startX + c * (cellS + 4.0f), startY, cellS, cellS };
                        DrawRectangleRec(rCell, Color{ 238, 217, 238, 255 });
                        DrawRectangleLinesEx(rCell, 1.5f, DARKGRAY);
                    }
                    drawCatMark(startX + cellS + 4.0f + cellS * 0.5f, startY + cellS * 0.5f, 26.0f);

                    const char* lbl = "Her satirda 1 kedi";
                    DrawText(lbl, cx + cardW / 2 - MeasureText(lbl, 17) / 2, cardY + cardH - 34, 17, DARKGRAY);
                } else {
                    const float boxS = 78.0f;
                    const float startX = cx + cardW * 0.5f - boxS * 0.5f;
                    const float startY = centerY - boxS * 0.5f;
                    Rectangle rBox = { startX, startY, boxS, boxS };
                    DrawRectangleRec(rBox, Color{ 222, 238, 212, 255 });
                    DrawRectangleLinesEx(rBox, 2.0f, DARKGREEN);
                    drawCatMark(startX + boxS * 0.5f, startY + boxS * 0.5f, 40.0f);

                    const char* lbl = "Her renkte 1 kedi";
                    DrawText(lbl, cx + cardW / 2 - MeasureText(lbl, 17) / 2, cardY + cardH - 34, 17, DARKGRAY);
                }
            }

            const int btnW = modalCfg.at("button_width").get<int>();
            const int btnH = modalCfg.at("button_height").get<int>();
            const int btnX = modalX + modalW / 2 - btnW / 2;
            const int btnY = modalY + modalH - 66;
            Vector2 mp = GetMousePosition();
            Rectangle closeBtn = { (float)btnX, (float)btnY, (float)btnW, (float)btnH };
            bool hoverClose = CheckCollisionPointRec(mp, closeBtn);

            DrawRectangleRec(closeBtn, hoverClose ? MAROON : RED);
            DrawRectangleLinesEx(closeBtn, 2.0f, DARKGRAY);
            const char* closeTxt = "Kapat";
            const int modalBtnFont = modalCfg.value("button_font_size", 20);
            const int modalBtnOffY = modalCfg.value("button_text_offset_y", 12);
            DrawText(closeTxt, btnX + btnW / 2 - MeasureText(closeTxt, modalBtnFont) / 2, btnY + modalBtnOffY, modalBtnFont, WHITE);

            if (hoverClose && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                showRulesModal = false;
            }
        }

        EndDrawing();
    }

        // Cikista dokulari, sesleri, arka plan thread'ini ve pencereyi sirayla kapat
        grid->unloadCatTexture();
        grid->unloadAngryCatTexture();
        grid->unloadSounds();
        CloseAudioDevice();
        UnloadTexture(canMamaTex);
        UnloadTexture(ruleCatTex);
        bgWorkerRunning.store(false);
    if (bgWorker.joinable()) {
        bgWorker.join();
    }
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        spdlog::info("Arka plan is parcacigi sonlandi. Toplam kontrol: {}, Son durum: {}", bgHeartbeatCount, bgLastEvent);
    }

    CloseWindow();
        spdlog::info("Oyun penceresi guvenle kapatildi.");
    } catch (const std::exception& e) {
        std::cerr << "Kritik hata: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
