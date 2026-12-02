from pathlib import Path
import re

path = Path("src/main.cpp")
src = path.read_text(encoding="utf-8")

if "#include <fstream>" not in src:
src = src.replace("#include <string>", "#include <fstream>\n#include <string>", 1)

target_init = "        constexpr int kTotalLevels = 200;\n        int currentLevel = 1;\n        LevelData levelData = LevelGenerator::generateLevel(currentLevel);"

replacement_init = (
"        constexpr int kTotalLevels = 200;\n"
"        enum class ScreenState { MENU, LEVELS, PLAYING };\n"
"        ScreenState screenState = ScreenState::MENU;\n"
"        int unlockedLevel = 1;\n"
"        int currentLevel = 1;\n"
"        int levelPage = 0;\n"
"        const std::string saveFile = \"save_progress.txt\";\n"
"        auto saveProgress = [&]() {\n"
"            std::ofstream out(saveFile);\n"
"            if (out.is_open()) { out << unlockedLevel << \" \" << currentLevel << \"\\n\"; }\n"
"        };\n"
"        {\n"
"            std::ifstream in(saveFile);\n"
"            int su = 1, sc = 1;\n"
"            if (in >> su >> sc) {\n"
"                if (su >= 1 && su <= kTotalLevels) unlockedLevel = su;\n"
"                currentLevel = (sc >= 1 && sc <= unlockedLevel) ? sc : unlockedLevel;\n"
"            }\n"
"            saveProgress();\n"
"        }\n"
"        LevelData levelData = LevelGenerator::generateLevel(currentLevel);"
)

assert target_init in src, "target_init bulunamadi"
src = src.replace(target_init, replacement_init, 1)

loop_marker = "        while (!WindowShouldClose()) {"
assert loop_marker in src, "loop_marker bulunamadi"

ui_block = (
"        while (!WindowShouldClose()) {\n"
"            if (screenState == ScreenState::MENU) {\n"
"                Vector2 mp = GetMousePosition();\n"
"                int btnW = 260, btnH = 56, btnX = screenWidth / 2 - btnW / 2;\n"
"                int playY = screenHeight / 2 - 40, levelsY = screenHeight / 2 + 34;\n"
"                bool hoverPlay = CheckCollisionPointRec(mp, { (float)btnX, (float)playY, (float)btnW, (float)btnH });\n"
"                bool hoverLevels = CheckCollisionPointRec(mp, { (float)btnX, (float)levelsY, (float)btnW, (float)btnH });\n"
"                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {\n"
"                    if (hoverPlay) { levelData = LevelGenerator::generateLevel(currentLevel); screenState = ScreenState::PLAYING; }\n"
"                    else if (hoverLevels) { levelPage = (currentLevel - 1) / 50; screenState = ScreenState::LEVELS; }\n"
"                }\n"
"                BeginDrawing(); ClearBackground(bgColor);\n"
"                const char* title = \"Zemzem'i Bul\";\n"
"                DrawText(title, screenWidth / 2 - MeasureText(title, 48) / 2, screenHeight / 2 - 140, 48, MAROON);\n"
"                std::string playLabel = \"Oyna (Bolum \" + std::to_string(currentLevel) + \")\";\n"
"                DrawRectangle(btnX, playY, btnW, btnH, hoverPlay ? DARKGREEN : GREEN);\n"
"                DrawRectangleLines(btnX, playY, btnW, btnH, DARKGRAY);\n"
"                DrawText(playLabel.c_str(), btnX + btnW / 2 - MeasureText(playLabel.c_str(), 22) / 2, playY + 17, 22, WHITE);\n"
"                const char* lvlLabel = \"Bolumler (1-200)\";\n"
"                DrawRectangle(btnX, levelsY, btnW, btnH, hoverLevels ? DARKBLUE : BLUE);\n"
"                DrawRectangleLines(btnX, levelsY, btnW, btnH, DARKGRAY);\n"
"                DrawText(lvlLabel, btnX + btnW / 2 - MeasureText(lvlLabel, 22) / 2, levelsY + 17, 22, WHITE);\n"
"                EndDrawing(); continue;\n"
"            }\n"
"            if (screenState == ScreenState::LEVELS) {\n"
"                Vector2 mp = GetMousePosition();\n"
"                int totalPages = (kTotalLevels + 49) / 50;\n"
"                int startLvl = levelPage * 50 + 1, endLvl = std::min(kTotalLevels, startLvl + 49);\n"
"                int cols = 10, cellW = 74, cellH = 44, gapX = 10, gapY = 10;\n"
"                int gridW = cols * cellW + (cols - 1) * gapX, startX = screenWidth / 2 - gridW / 2, startY = 120;\n"
"                int backW = 140, backH = 44, backX = screenWidth / 2 - backW / 2, backY = screenHeight - 75;\n"
"                bool hoverBack = CheckCollisionPointRec(mp, { (float)backX, (float)backY, (float)backW, (float)backH });\n"
"                int prevX = startX, prevY = startY + 5 * (cellH + gapY) + 16, navW = 150, navH = 38;\n"
"                int nextX = startX + gridW - navW, nextY = prevY;\n"
"                bool hoverPrev = (levelPage > 0) && CheckCollisionPointRec(mp, { (float)prevX, (float)prevY, (float)navW, (float)navH });\n"
"                bool hoverNext = (levelPage < totalPages - 1) && CheckCollisionPointRec(mp, { (float)nextX, (float)nextY, (float)navW, (float)navH });\n"
"                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {\n"
"                    if (hoverBack) { screenState = ScreenState::MENU; }\n"
"                    else if (hoverPrev) { --levelPage; }\n"
"                    else if (hoverNext) { ++levelPage; }\n"
"                    else {\n"
"                        for (int lvl = startLvl; lvl <= endLvl; ++lvl) {\n"
"                            int idx = lvl - startLvl, r = idx / cols, c = idx % cols;\n"
"                            Rectangle box = { (float)(startX + c * (cellW + gapX)), (float)(startY + r * (cellH + gapY)), (float)cellW, (float)cellH };\n"
"                            if (CheckCollisionPointRec(mp, box) && lvl <= unlockedLevel) {\n"
"                                currentLevel = lvl; saveProgress();\n"
"                                levelData = LevelGenerator::generateLevel(currentLevel);\n"
"                                screenState = ScreenState::PLAYING; break;\n"
"                            }\n"
"                        }\n"
"                    }\n"
"                }\n"
"                BeginDrawing(); ClearBackground(bgColor);\n"
"                std::string header = \"Bolum Secimi (Acik: \" + std::to_string(unlockedLevel) + \" / \" + std::to_string(kTotalLevels) + \")\";\n"
"                DrawText(header.c_str(), screenWidth / 2 - MeasureText(header.c_str(), 28) / 2, 45, 28, MAROON);\n"
"                std::string pageTxt = \"Sayfa \" + std::to_string(levelPage + 1) + \" / \" + std::to_string(totalPages);\n"
"                DrawText(pageTxt.c_str(), screenWidth / 2 - MeasureText(pageTxt.c_str(), 20) / 2, 85, 20, DARKGRAY);\n"
"                for (int lvl = startLvl; lvl <= endLvl; ++lvl) {\n"
"                    int idx = lvl - startLvl, r = idx / cols, c = idx % cols;\n"
"                    Rectangle box = { (float)(startX + c * (cellW + gapX)), (float)(startY + r * (cellH + gapY)), (float)cellW, (float)cellH };\n"
"                    bool isUnlocked = (lvl <= unlockedLevel), isCurrent = (lvl == currentLevel);\n"
"                    bool hover = isUnlocked && CheckCollisionPointRec(mp, box);\n"
"                    Color fill = !isUnlocked ? LIGHTGRAY : (hover ? DARKGREEN : (isCurrent ? GOLD : SKYBLUE));\n"
"                    DrawRectangleRec(box, fill);\n"
"                    DrawRectangleLinesEx(box, 2.0f, isUnlocked ? DARKGRAY : GRAY);\n"
"                    std::string label = isUnlocked ? std::to_string(lvl) : (std::to_string(lvl) + \"*\");\n"
"                    DrawText(label.c_str(), (int)box.x + cellW / 2 - MeasureText(label.c_str(), 18) / 2, (int)box.y + 12, 18, isUnlocked ? BLACK : DARKGRAY);\n"
"                }\n"
"                if (levelPage > 0) {\n"
"                    DrawRectangle(prevX, prevY, navW, navH, hoverPrev ? DARKGRAY : LIGHTGRAY);\n"
"                    DrawRectangleLines(prevX, prevY, navW, navH, DARKGRAY);\n"
"                    DrawText(\"< Onceki\", prevX + 28, prevY + 9, 18, BLACK);\n"
"                }\n"
"                if (levelPage < totalPages - 1) {\n"
"                    DrawRectangle(nextX, nextY, navW, navH, hoverNext ? DARKGRAY : LIGHTGRAY);\n"
"                    DrawRectangleLines(nextX, nextY, navW, navH, DARKGRAY);\n"
"                    DrawText(\"Sonraki >\", nextX + 28, nextY + 9, 18, BLACK);\n"
"                }\n"
"                DrawRectangle(backX, backY, backW, backH, hoverBack ? MAROON : RED);\n"
"                DrawRectangleLines(backX, backY, backW, backH, DARKGRAY);\n"
"                DrawText(\"Geri\", backX + backW / 2 - MeasureText(\"Geri\", 22) / 2, backY + 11, 22, WHITE);\n"
"                EndDrawing(); continue;\n"
"            }\n"
"            if (IsKeyPressed(KEY_ESCAPE)) { screenState = ScreenState::MENU; continue; }"
)

src = src.replace(loop_marker, ui_block, 1)

src = src.replace(
"++currentLevel;\n                levelData = LevelGenerator::generateLevel(currentLevel);",
"++currentLevel; if (currentLevel > unlockedLevel) unlockedLevel = currentLevel; saveProgress();\n                levelData = LevelGenerator::generateLevel(currentLevel);",
1
)
src = src.replace(
"--currentLevel;\n                levelData = LevelGenerator::generateLevel(currentLevel);",
"--currentLevel; saveProgress();\n                levelData = LevelGenerator::generateLevel(currentLevel);",
1
)

pattern = re.compile(r"([ \t]*)if\s*\(\s*grid->isSolved\(\)[^\n]*\)\s*\{(.*?)\n\1\}", re.DOTALL)
def repl_fn(m):
ind, body = m.group(1), m.group(2)
extra = f"\n{ind}    if (currentLevel < kTotalLevels && currentLevel + 1 > unlockedLevel) unlockedLevel = currentLevel + 1;\n{ind}    saveProgress();"
return f"{ind}if (grid->isSolved()) {{{body}{extra}\n{ind}}}"

src, _ = pattern.subn(repl_fn, src, count=1)

btn_code = (
"ClearBackground(bgColor);\n"
"            if (screenState == ScreenState::PLAYING) {\n"
"                int exX = 20, exY = 20, exW = 140, exH = 38;\n"
"                Vector2 mp = GetMousePosition();\n"
"                bool hov = CheckCollisionPointRec(mp, { (float)exX, (float)exY, (float)exW, (float)exH });\n"
"                if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { screenState = ScreenState::MENU; EndDrawing(); continue; }\n"
"                DrawRectangle(exX, exY, exW, exH, hov ? MAROON : RED);\n"
"                DrawRectangleLines(exX, exY, exW, exH, DARKGRAY);\n"
"                DrawText(\"Cikis (ESC)\", exX + 14, exY + 10, 18, WHITE);\n"
"            }"
)
assert "ClearBackground(bgColor);" in s if False else "ClearBackground(bgColor);" in src
src = src.replace("ClearBackground(bgColor);", btn_code, 1)

path.write_text(src, encoding="utf-8")
print("PATCH_OK")
