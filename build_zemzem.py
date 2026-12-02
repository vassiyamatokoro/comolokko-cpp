from pathlib import Path

main_path = Path("src/main.cpp")
bak_path = Path("src/main.cpp.bak")
src = bak_path.read_text(encoding="utf-8")

if "#include <fstream>" not in src:
src = src.replace("#include <string>", "#include <fstream>\n#include <string>", 1)

old_seq = """        constexpr int kTotalLevels = 200;
    int currentLevel = 1;
    LevelData levelData = LevelGenerator::generateLevel(currentLevel);

    while (!WindowShouldClose()) {"""

new_seq = """        constexpr int kTotalLevels = 200;
    enum class ScreenState { MENU, LEVELS, PLAYING };
    ScreenState screenState = ScreenState::MENU;

    int unlockedLevel = 1;
    int currentLevel = 1;
    int levelPage = 0;
    const std::string saveFile = "save_progress.txt";

    auto saveProgress = [&]() {
        std::ofstream out(saveFile);
        if (out.is_open()) {
            out << unlockedLevel << " " << currentLevel << "\\n";
        }
    };

    {
        std::ifstream in(saveFile);
        int su = 1, sc = 1;
        if (in >> su >> sc) {
            if (su >= 1 && su <= kTotalLevels) unlockedLevel = su;
            if (sc >= 1 && sc <= unlockedLevel) currentLevel = sc;
            else currentLevel = unlockedLevel;
        }
        saveProgress();
    }

    LevelData levelData = LevelGenerator::generateLevel(currentLevel);

    while (!WindowShouldClose()) {
        if (screenState == ScreenState::PLAYING && IsKeyPressed(KEY_ESCAPE)) {
            screenState = ScreenState::MENU;
            continue;
        }

        if (screenState == ScreenState::MENU) {
            Vector2 mp = GetMousePosition();
            int btnW = 260, btnH = 56;
            int btnX = screenWidth / 2 - btnW / 2;
            int playY = screenHeight / 2 - 40;
            int levelsY = screenHeight / 2 + 34;

            bool hp = CheckCollisionPointRec(mp, { (float)btnX, (float)playY, (float)btnW, (float)btnH });
            bool hl = CheckCollisionPointRec(mp, { (float)btnX, (float)levelsY, (float)btnW, (float)btnH });

            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                if (hp) {
                    levelData = LevelGenerator::generateLevel(currentLevel);
                    screenState = ScreenState::PLAYING;
                } else if (hl) {
                    levelPage = (currentLevel - 1) / 50;
                    screenState = ScreenState::LEVELS;
                }
            }

            BeginDrawing();
            ClearBackground(bgColor);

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

            EndDrawing();
            continue;
        }

        if (screenState == ScreenState::LEVELS) {
            Vector2 mp = GetMousePosition();
            int totalPages = (kTotalLevels + 49) / 50;
            int startLvl = levelPage * 50 + 1;
            int endLvl = std::min(kTotalLevels, startLvl + 49);

            int cols = 10, cellW = 74, cellH = 44, gapX = 10, gapY = 10;
            int gridW = cols * cellW + (cols - 1) * gapX;
            int startX = screenWidth / 2 - gridW / 2;
            int startY = 120;

            int backW = 140, backH = 44;
            int backX = screenWidth / 2 - backW / 2;
            int backY = screenHeight - 75;
            bool hb = CheckCollisionPointRec(mp, { (float)backX, (float)backY, (float)backW, (float)backH });

            int prevX = startX, prevY = startY + 5 * (cellH + gapY) + 16, navW = 150, navH = 38;
            int nextX = startX + gridW - navW, nextY = prevY;
            bool hpr = (levelPage > 0) && CheckCollisionPointRec(mp, { (float)prevX, (float)prevY, (float)navW, (float)navH });
            bool hn = (levelPage < totalPages - 1) && CheckCollisionPointRec(mp, { (float)nextX, (float)nextY, (float)navW, (float)navH });

            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                if (hb) {
                    screenState = ScreenState::MENU;
                } else if (hpr) {
                    --levelPage;
                } else if (hn) {
                    ++levelPage;
                } else {
                    for (int lvl = startLvl; lvl <= endLvl; ++lvl) {
                        int idx = lvl - startLvl;
                        int r = idx / cols;
                        int c = idx % cols;
                        Rectangle box = {
                            (float)(startX + c * (cellW + gapX)),
                            (float)(startY + r * (cellH + gapY)),
                            (float)cellW,
                            (float)cellH
                        };
                        if (CheckCollisionPointRec(mp, box) && lvl <= unlockedLevel) {
                            currentLevel = lvl;
                            saveProgress();
                            levelData = LevelGenerator::generateLevel(currentLevel);
                            screenState = ScreenState::PLAYING;
                            break;
                        }
                    }
                }
            }

            BeginDrawing();
            ClearBackground(bgColor);

            std::string hdr = "Bolum Secimi (Acik: " + std::to_string(unlockedLevel) + " / " + std::to_string(kTotalLevels) + ")";
            DrawText(hdr.c_str(), screenWidth / 2 - MeasureText(hdr.c_str(), 28) / 2, 45, 28, MAROON);

            std::string pt = "Sayfa " + std::to_string(levelPage + 1) + " / " + std::to_string(totalPages);
            DrawText(pt.c_str(), screenWidth / 2 - MeasureText(pt.c_str(), 20) / 2, 85, 20, DARKGRAY);

            for (int lvl = startLvl; lvl <= endLvl; ++lvl) {
                int idx = lvl - startLvl;
                int r = idx / cols;
                int c = idx % cols;
                Rectangle box = {
                    (float)(startX + c * (cellW + gapX)),
                    (float)(startY + r * (cellH + gapY)),
                    (float)cellW,
                    (float)cellH
                };
                bool u = (lvl <= unlockedLevel);
                bool cur = (lvl == currentLevel);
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

            EndDrawing();
            continue;
        }"""

assert old_seq in src, "old_seq bulunamadi"
src = src.replace(old_seq, new_seq, 1)

src = src.replace(
"++currentLevel;\n                levelData = LevelGenerator::generateLevel(currentLevel);",
"++currentLevel;\n                if (currentLevel > unlockedLevel) unlockedLevel = currentLevel;\n                saveProgress();\n                levelData = LevelGenerator::generateLevel(currentLevel);",
1
)
src = src.replace(
"--currentLevel;\n                levelData = LevelGenerator::generateLevel(currentLevel);",
"--currentLevel;\n                saveProgress();\n                levelData = LevelGenerator::generateLevel(currentLevel);",
1
)

exit_draw = """ClearBackground(bgColor);
        if (screenState == ScreenState::PLAYING) {
            int exX = 20, exY = 20, exW = 140, exH = 38;
            Vector2 mp = GetMousePosition();
            bool hov = CheckCollisionPointRec(mp, { (float)exX, (float)exY, (float)exW, (float)exH });
            if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                screenState = ScreenState::MENU;
                EndDrawing();
                continue;
            }
            DrawRectangle(exX, exY, exW, exH, hov ? MAROON : RED);
            DrawRectangleLines(exX, exY, exW, exH, DARKGRAY);
            DrawText("Cikis (ESC)", exX + 14, exY + 10, 18, WHITE);
        }"""

assert "ClearBackground(bgColor);" in src, "ClearBackground bulunamadi"
src = src.replace("ClearBackground(bgColor);", exit_draw, 1)

main_path.write_text(src, encoding="utf-8")
print("BUILD_ZEMZEM_OK")
