#pragma once

#include <cstddef>
#include <queue>
#include <vector>
#include <raylib.h>

enum class CellState {
    Empty,
    Blocked,
    Active,
    MarkX,
    Cat
};

struct GridConfig {
    int rows{6};
    int cols{6};
    int cellSize{56};
    int padding{4};
    int offsetX{280};
    int offsetY{130};
    Color cellColor{255, 252, 245, 255};
    Color borderColor{120, 110, 100, 255};
};

struct LevelData {
    int levelNumber{1};
    int size{6};
    std::vector<std::vector<int>> regions;
    std::vector<std::vector<bool>> solution;
};

class Grid {
public:
    explicit Grid(const GridConfig& config);

    void loadCatTexture(const char* path);
    void unloadCatTexture();
    void loadAngryCatTexture(const char* path);
    void unloadAngryCatTexture();
    void loadSounds(const char* sweet1Path, const char* sweet2Path, const char* sweet3Path, const char* angryPath, const char* levelStartPath = "");
    void unloadSounds();

    void loadLevel(const LevelData& level);
    void handleClick(Vector2 mousePos, int mouseButton);
    void update(float dt);

    void reset();
    void draw() const;
    bool isInside(int row, int col) const noexcept;
    CellState getCell(int row, int col) const;
    bool setCell(int row, int col, CellState state);

    int rows() const noexcept { return config_.rows; }
    int cols() const noexcept { return config_.cols; }
    int lives() const noexcept { return lives_; }
    int maxLives() const noexcept { return maxLives_; }
    bool isSolved() const noexcept { return solved_; }
    bool isGameOver() const noexcept { return lives_ <= 0; }
    int placedCatsCount() const noexcept { return placedCats_; }
    int bottomY() const noexcept;

private:
    static Color regionPaletteColor(int regionId);
    void recalculateSolved();
    void enqueueSweetSequence();

    GridConfig config_;
    std::vector<std::vector<CellState>> cells_;
    std::vector<std::vector<int>> regions_;
    std::vector<std::vector<bool>> solution_;
    std::vector<std::vector<bool>> wrongCells_;

    Texture2D catTexture_{};
    bool catTextureLoaded_{false};
    Texture2D angryCatTexture_{};
    bool angryCatTextureLoaded_{false};

    Sound sweetSounds_[3]{};
    bool sweetLoaded_[3]{false, false, false};
    Sound angryMeowSound_{};
    bool angryMeowLoaded_{false};
    Sound levelStartSound_{};
    bool levelStartLoaded_{false};
    std::queue<int> sweetQueue_;
    int activeSweetIndex_{-1};

    int lives_{3};
    int maxLives_{3};
    int placedCats_{0};
    bool solved_{false};
    float introElapsed_{0.0f};
};
