// Bu dosya bulmaca tahtasini (izgara), renk bolgelerini, ses ve gorsel
// dokulari yuklemeyi, fare tiklamalarini islemeyi ve ekrana cizimi yonetir.
#include "Grid.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <spdlog/spdlog.h>

// Tahta hucrelerini, bolgeleri, dogru cozum haritasini ve hatali hamle listesini boyutlandirir
Grid::Grid(const GridConfig& config)
    : config_(config),
      cells_(static_cast<std::size_t>(config.rows),
             std::vector<CellState>(static_cast<std::size_t>(config.cols), CellState::Empty)),
      regions_(static_cast<std::size_t>(config.rows),
               std::vector<int>(static_cast<std::size_t>(config.cols), 0)),
      solution_(static_cast<std::size_t>(config.rows),
                std::vector<bool>(static_cast<std::size_t>(config.cols), false)),
      wrongCells_(static_cast<std::size_t>(config.rows),
                  std::vector<bool>(static_cast<std::size_t>(config.cols), false)) {
    spdlog::info("Izgara olusturuldu: {}x{}", config_.rows, config_.cols);
}

// Bolge numarasina gore 12 pastel renkten birini secer (fazla bolgede mod ile basa doner)
Color Grid::regionPaletteColor(int regionId) {
    static constexpr std::array<Color, 12> kPalette{
        Color{232, 204, 204, 255},
        Color{204, 224, 236, 255},
        Color{212, 232, 206, 255},
        Color{244, 228, 194, 255},
        Color{222, 210, 238, 255},
        Color{242, 214, 192, 255},
        Color{198, 232, 228, 255},
        Color{236, 212, 228, 255},
        Color{226, 232, 198, 255},
        Color{210, 218, 236, 255},
        Color{238, 222, 212, 255},
        Color{216, 234, 218, 255}
    };
    const int idx = ((regionId % static_cast<int>(kPalette.size())) + static_cast<int>(kPalette.size())) %
                    static_cast<int>(kPalette.size());
    return kPalette[static_cast<std::size_t>(idx)];
}

// Normal kedi gorselini yukler; onceden yuklu doku varsa once bellekten bosaltir
void Grid::loadCatTexture(const char* path) {
    if (catTextureLoaded_) {
        UnloadTexture(catTexture_);
        catTextureLoaded_ = false;
    }

    Texture2D tex = LoadTexture(path);
    if (tex.id == 0) {
        spdlog::warn("Kedi dokusu yuklenemedi: {}", path);
        return;
    }

    catTexture_ = tex;
    catTextureLoaded_ = true;
    spdlog::info("Kedi dokusu yuklendi: {} ({}x{})", path, catTexture_.width, catTexture_.height);
}

// Yuklu kedi gorselini bellekten temizler
void Grid::unloadCatTexture() {
    if (catTextureLoaded_) {
        UnloadTexture(catTexture_);
        catTexture_ = {};
        catTextureLoaded_ = false;
        spdlog::info("Kedi dokusu bosaltildi.");
    }
}

// Hatali hamlede gosterilen kizgin kedi gorselini yukler
void Grid::loadAngryCatTexture(const char* path) {
    if (angryCatTextureLoaded_) {
        UnloadTexture(angryCatTexture_);
        angryCatTextureLoaded_ = false;
    }

    Texture2D tex = LoadTexture(path);
    if (tex.id == 0) {
        spdlog::warn("Kizgin kedi dokusu yuklenemedi: {}", path);
        return;
    }

    angryCatTexture_ = tex;
    angryCatTextureLoaded_ = true;
    spdlog::info("Kizgin kedi dokusu yuklendi: {} ({}x{})", path, angryCatTexture_.width, angryCatTexture_.height);
}

// Yuklu kizgin kedi gorselini bellekten temizler
void Grid::unloadAngryCatTexture() {
    if (angryCatTextureLoaded_) {
        UnloadTexture(angryCatTexture_);
        angryCatTexture_ = {};
        angryCatTextureLoaded_ = false;
        spdlog::info("Kizgin kedi dokusu bosaltildi.");
    }
}

// Dogru kedi, kizgin kedi ve carpi ses dosyalarini yukler
void Grid::loadSounds(const char* sweet1Path, const char* sweet2Path, const char* sweet3Path, const char* angryPath, const char* crossPath) {
    unloadSounds();

    const char* sweetPaths[3]{sweet1Path, sweet2Path, sweet3Path};
    for (int i = 0; i < 3; ++i) {
        if (FileExists(sweetPaths[i])) {
            Sound s = LoadSound(sweetPaths[i]);
            if (s.frameCount > 0) {
                sweetSounds_[i] = s;
                sweetLoaded_[i] = true;
                spdlog::info("Dogru kedi sesi {} yuklendi: {}", i + 1, sweetPaths[i]);
            } else {
                spdlog::warn("Dogru kedi sesi {} okunamadi: {}", i + 1, sweetPaths[i]);
            }
        } else {
            spdlog::warn("Dogru kedi ses dosyasi {} bulunamadi: {}", i + 1, sweetPaths[i]);
        }
    }

    if (FileExists(angryPath)) {
        Sound a = LoadSound(angryPath);
        if (a.frameCount > 0) {
            angryMeowSound_ = a;
            angryMeowLoaded_ = true;
            spdlog::info("Kizgin kedi sesi yuklendi: {}", angryPath);
        } else {
            spdlog::warn("Kizgin kedi sesi okunamadi: {}", angryPath);
        }
    } else {
        spdlog::warn("Kizgin kedi ses dosyasi bulunamadi: {}", angryPath);
    }

    if (crossPath != nullptr && FileExists(crossPath)) {
        Sound c = LoadSound(crossPath);
        if (c.frameCount > 0) {
            crossSound_ = c;
            crossLoaded_ = true;
            spdlog::info("Carpi sesi yuklendi: {}", crossPath);
        } else {
            spdlog::warn("Carpi sesi okunamadi: {}", crossPath);
        }
    } else {
        spdlog::warn("Carpi ses dosyasi bulunamadi: {}", crossPath ? crossPath : "(null)");
    }
}

// Tum yuklu sesleri ve ses kuyrugunu temizler
void Grid::unloadSounds() {
    while (!sweetQueue_.empty()) {
        sweetQueue_.pop();
    }
    activeSweetIndex_ = -1;

    for (int i = 0; i < 3; ++i) {
        if (sweetLoaded_[i]) {
            UnloadSound(sweetSounds_[i]);
            sweetSounds_[i] = {};
            sweetLoaded_[i] = false;
        }
    }
    if (angryMeowLoaded_) {
        UnloadSound(angryMeowSound_);
        angryMeowSound_ = {};
        angryMeowLoaded_ = false;
    }
    if (crossLoaded_) {
        UnloadSound(crossSound_);
        crossSound_ = {};
        crossLoaded_ = false;
    }
}

// Yuklu dogru kedi seslerinden rastgele birini calinmak uzere siraya ekler
void Grid::enqueueSweetSequence() {
while (!sweetQueue_.empty()) {
    sweetQueue_.pop();
}
activeSweetIndex_ = -1;

int loaded[3]{};
int count = 0;
for (int i = 0; i < 3; ++i) {
    if (sweetLoaded_[i]) {
        loaded[count++] = i;
    }
}
if (count > 0) {
    sweetQueue_.push(loaded[GetRandomValue(0, count - 1)]);
}
}

// Bolum verisini alir; kare boyutunu ve tahtanin ekrandaki ortalanmis konumunu ayarlar
void Grid::loadLevel(const LevelData& level) {
    config_.rows = level.size;
    config_.cols = level.size;

    // Tahta buyudukce kare boyutunu 34..72 piksel araliginda sinirla
    const int maxGridSpan = 440;
    const int computedCell = (maxGridSpan - (config_.cols - 1) * config_.padding) / config_.cols;
    config_.cellSize = (computedCell < 34) ? 34 : ((computedCell > 72) ? 72 : computedCell);

    const int totalW = config_.cols * config_.cellSize + (config_.cols - 1) * config_.padding;
    const int totalH = config_.rows * config_.cellSize + (config_.rows - 1) * config_.padding;
    config_.offsetX = (1024 - totalW) / 2;
    config_.offsetY = 140 + (450 - totalH) / 2;

    cells_.assign(static_cast<std::size_t>(config_.rows),
                  std::vector<CellState>(static_cast<std::size_t>(config_.cols), CellState::Empty));
    regions_ = level.regions;
    solution_ = level.solution;
    wrongCells_.assign(static_cast<std::size_t>(config_.rows),
                       std::vector<bool>(static_cast<std::size_t>(config_.cols), false));

    lives_ = maxLives_;
    placedCats_ = 0;
    solved_ = false;
    spdlog::info("Bolum {} yuklendi ({}x{}).", level.levelNumber, config_.rows, config_.cols);
}

// Siradaki dogru kedi sesini oynatir ve biten sesin durumunu gunceller
void Grid::update(float dt) {
    (void)dt;
    if (activeSweetIndex_ >= 0 && activeSweetIndex_ < 3 && sweetLoaded_[activeSweetIndex_]) {
        if (!IsSoundPlaying(sweetSounds_[activeSweetIndex_])) {
            activeSweetIndex_ = -1;
        }
    }

    if (activeSweetIndex_ == -1 && !sweetQueue_.empty()) {
        const int nextIdx = sweetQueue_.front();
        sweetQueue_.pop();
        if (nextIdx >= 0 && nextIdx < 3 && sweetLoaded_[nextIdx]) {
            PlaySound(sweetSounds_[nextIdx]);
            activeSweetIndex_ = nextIdx;
        }
    }
}

// Yerlesen kedileri sayar ve dogru cozumle tam eslesiyorsa bolumu cozulmus sayar
void Grid::recalculateSolved() {
    int cats = 0;
    bool allMatchesSolution = true;

    for (int r = 0; r < config_.rows; ++r) {
        for (int c = 0; c < config_.cols; ++c) {
            const std::size_t sr = static_cast<std::size_t>(r);
            const std::size_t sc = static_cast<std::size_t>(c);
            const bool hasCat = (cells_[sr][sc] == CellState::Cat);
            if (hasCat) {
                ++cats;
            }
            if (hasCat != solution_[sr][sc]) {
                allMatchesSolution = false;
            }
        }
    }

    placedCats_ = cats;
    solved_ = (lives_ > 0) && (cats == config_.rows) && allMatchesSolution;
}

// Fare tiklamasini hucre koordinatina cevirir ve kedi/carpi/can mantigini isletir
void Grid::handleClick(Vector2 mousePos, int mouseButton) {
    if (solved_ || isGameOver()) {
        return;
    }

    // Piksel koordinatini [satir][sutun] indeksine cevir ve kare sinirini dogrula
    const int step = config_.cellSize + config_.padding;
    const int col = static_cast<int>((mousePos.x - static_cast<float>(config_.offsetX)) / static_cast<float>(step));
    const int row = static_cast<int>((mousePos.y - static_cast<float>(config_.offsetY)) / static_cast<float>(step));

    if (!isInside(row, col)) {
        return;
    }

    const int cellX = config_.offsetX + col * step;
    const int cellY = config_.offsetY + row * step;
    if (mousePos.x < static_cast<float>(cellX) || mousePos.x > static_cast<float>(cellX + config_.cellSize) ||
        mousePos.y < static_cast<float>(cellY) || mousePos.y > static_cast<float>(cellY + config_.cellSize)) {
        return;
    }

    const std::size_t sr = static_cast<std::size_t>(row);
    const std::size_t sc = static_cast<std::size_t>(col);
    CellState& state = cells_[sr][sc];
    if (state == CellState::Blocked || wrongCells_[sr][sc]) {
        return;
    }

    // Sag tik: isaretli carpiyi (MarkX) kaldirir
    if (mouseButton == MOUSE_BUTTON_RIGHT) {
        if (state == CellState::MarkX) {
            state = CellState::Empty;
        }
        recalculateSolved();
        return;
    }

    // Sol tik: bos -> X -> kedi (veya hataliysa can azaltma) -> bos dongusu
    if (mouseButton == MOUSE_BUTTON_LEFT) {
        if (state == CellState::Empty) {
            state = CellState::MarkX;
            if (crossLoaded_) {
                PlaySound(crossSound_);
            }
        } else if (state == CellState::MarkX) {
            if (solution_[sr][sc]) {
                state = CellState::Cat;
                enqueueSweetSequence();
                spdlog::info("Dogru kedi yerlestirildi: ({}, {})", row, col);
            } else {
                wrongCells_[sr][sc] = true;
                state = CellState::Empty;
                lives_ -= 1;
                if (angryMeowLoaded_) {
                    PlaySound(angryMeowSound_);
                }
                spdlog::warn("Hatali kedi konumu: ({}, {}) | Kalan can: {}", row, col, lives_);
            }
        } else if (state == CellState::Cat) {
            state = CellState::Empty;
        }
        recalculateSolved();
    }
}

// Mevcut bolumdeki hucreleri, hatali isaretleri ve can sayisini sifirlar
void Grid::reset() {
    for (auto& row : cells_) {
        for (auto& cell : row) {
            cell = CellState::Empty;
        }
    }
    for (auto& row : wrongCells_) {
        std::fill(row.begin(), row.end(), false);
    }
    lives_ = maxLives_;
    placedCats_ = 0;
    solved_ = false;
    spdlog::info("Izgara sifirlandi.");
}

bool Grid::isInside(int row, int col) const noexcept {
    return row >= 0 && row < config_.rows && col >= 0 && col < config_.cols;
}

CellState Grid::getCell(int row, int col) const {
    if (!isInside(row, col)) {
        return CellState::Empty;
    }
    return cells_[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
}

bool Grid::setCell(int row, int col, CellState state) {
    if (!isInside(row, col)) {
        spdlog::warn("Gecersiz hucre koordinati: ({}, {})", row, col);
        return false;
    }
    cells_[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)] = state;
    recalculateSolved();
    return true;
}

// Her hucrenin zemin rengini, sinir cizgisini ve kizgin kedi / X / kedi simgesini cizer
void Grid::draw() const {
    for (int r = 0; r < config_.rows; ++r) {
        for (int c = 0; c < config_.cols; ++c) {
            const std::size_t sr = static_cast<std::size_t>(r);
            const std::size_t sc = static_cast<std::size_t>(c);

            const int x = config_.offsetX + c * (config_.cellSize + config_.padding);
            const int y = config_.offsetY + r * (config_.cellSize + config_.padding);

            Color fill = regionPaletteColor(regions_[sr][sc]);
            const CellState state = cells_[sr][sc];
            if (state == CellState::Blocked) {
                fill = LIGHTGRAY;
            } else if (state == CellState::Active) {
                fill = SKYBLUE;
            }

            const bool isWrong = wrongCells_[sr][sc];
            if (isWrong) {
                fill = Color{139, 0, 0, 255};
            }

            DrawRectangle(x, y, config_.cellSize, config_.cellSize, fill);
            DrawRectangleLines(x, y, config_.cellSize, config_.cellSize, config_.borderColor);

            const float fx = static_cast<float>(x);
            const float fy = static_cast<float>(y);
            const float fsize = static_cast<float>(config_.cellSize);
            const float pad = fsize * 0.18f;

            if (isWrong && angryCatTextureLoaded_) {
                const Rectangle src{0.0f, 0.0f, static_cast<float>(angryCatTexture_.width), static_cast<float>(angryCatTexture_.height)};
                const Rectangle dst{fx + 3.0f, fy + 3.0f, fsize - 6.0f, fsize - 6.0f};
                DrawTexturePro(angryCatTexture_, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
            } else if (state == CellState::MarkX) {
                DrawLineEx({fx + pad, fy + pad}, {fx + fsize - pad, fy + fsize - pad}, 3.5f, MAROON);
                DrawLineEx({fx + fsize - pad, fy + pad}, {fx + pad, fy + fsize - pad}, 3.5f, MAROON);
            } else if (state == CellState::Cat && catTextureLoaded_) {
                const Rectangle src{0.0f, 0.0f, static_cast<float>(catTexture_.width), static_cast<float>(catTexture_.height)};
                const Rectangle dst{fx + 3.0f, fy + 3.0f, fsize - 6.0f, fsize - 6.0f};
                DrawTexturePro(catTexture_, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
            }
        }
    }
}
