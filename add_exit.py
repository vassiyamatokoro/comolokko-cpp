from pathlib import Path

p = Path("src/main.cpp")
s = p.read_text(encoding="utf-8")

esc_line = "if (IsKeyPressed(KEY_ESCAPE) && screenState == ScreenState::PLAYING) { screenState = ScreenState::MENU; continue; }"
if esc_line not in s:
s = s.replace("while (!WindowShouldClose()) {", "while (!WindowShouldClose()) {\n            " + esc_line, 1)

btn_code = (
"ClearBackground(bgColor);\n"
"            if (screenState == ScreenState::PLAYING) {\n"
"                int exX = 20, exY = 20, exW = 140, exH = 38;\n"
"                Vector2 mp = GetMousePosition();\n"
"                bool hov = CheckCollisionPointRec(mp, { (float)exX, (float)exY, (float)exW, (float)exH });\n"
"                if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {\n"
"                    screenState = ScreenState::MENU;\n"
"                    EndDrawing();\n"
"                    continue;\n"
"                }\n"
"                DrawRectangle(exX, exY, exW, exH, hov ? MAROON : RED);\n"
"                DrawRectangleLines(exX, exY, exW, exH, DARKGRAY);\n"
"                DrawText(\"Cikis (ESC)\", exX + 14, exY + 10, 18, WHITE);\n"
"            }"
)

assert "ClearBackground(bgColor);" in s, "ClearBackground bulunamadi"
s = s.replace("ClearBackground(bgColor);", btn_code, 1)
p.write_text(s, encoding="utf-8")
print("Cikis (ESC) eklendi.")
