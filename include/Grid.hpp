#pragma once

// Bulmaca tahtasinin (Grid) veri yapilarini, hucre durumlarini,
// ses/doku yukleme arayuzunu ve oyun tahtasi sinifini tanimlayan baslik dosyasi.
#include <cstddef>
#include <queue>
#include <vector>
#include <raylib.h>

// Bir tahta karesinin alabilecegi olasi durumlar
enum class CellState {
    Empty,   // Bos kare
    Blocked, // Engelli kare
    Active,  // Aktif/vurgulu kare
    MarkX,   // Oyuncunun "kedi olamaz" diye isaretledigi carpi (X)
    Cat      // Yerlestirilmis kedi
};

// Izgara boyutunu, kare araligini, ekrandaki konumunu ve renklerini tutan ayar yapisi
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

// Tek bir bolume ait cozum matrisini ve renk bolgesi haritasini tasiyan veri yapisi
struct LevelData {
    int levelNumber{1};
    int size{6};
    std::vector<std::vector<int>> regions;  // Her karenin ait oldugu renk/bolge kimligi
    std::vector<std::vector<bool>> solution; // Dogru kedi konumlarini gosteren matris
};

// Bulmaca tahtasinin durumunu, girdilerini, ses/gorsel kaynaklarini ve cizimini yonetir
class Grid {
public:
    explicit Grid(const GridConfig& config);

    // Kedi, kizgin kedi dokulari ve ses efektleri icin yukleme/bosaltma fonksiyonlari
    void loadCatTexture(const char* path);
    void unloadCatTexture();
    void loadAngryCatTexture(const char* path);
    void unloadAngryCatTexture();
    void loadSounds(const char* sweet1Path, const char* sweet2Path, const char* sweet3Path, const char* angryPath, const char* crossPath = "assets/cross.wav");
    void unloadSounds();

    // Bolum yukleme, tiklama isleme ve ses/durum guncelleme
    void loadLevel(const LevelData& level);
    void handleClick(Vector2 mousePos, int mouseButton);
    void update(float dt);

    // Tahtayi sifirlama, cizme ve hucre sorgulama/degistirme
    void reset();
    void draw() const;
    bool isInside(int row, int col) const noexcept;
    CellState getCell(int row, int col) const;
    bool setCell(int row, int col, CellState state);

    // Disaridan tahta ve oyuncu durumunu okumak icin yardimci getter fonksiyonlari
    int rows() const noexcept { return config_.rows; }
    int cols() const noexcept { return config_.cols; }
    int lives() const noexcept { return lives_; }
    int maxLives() const noexcept { return maxLives_; }
    bool isSolved() const noexcept { return solved_; }
    bool isGameOver() const noexcept { return lives_ <= 0; }
    int placedCatsCount() const noexcept { return placedCats_; }

private:
    static Color regionPaletteColor(int regionId); // Bolge ID'sine gore pastel renk uretir
    void recalculateSolved();                      // Kedi sayisi ve cozum eslesmesini kontrol eder
    void enqueueSweetSequence();                   // Siraya rastgele dogru kedi sesi ekler

    GridConfig config_;
    std::vector<std::vector<CellState>> cells_;   // Guncel hucre durumlari (bos, X, kedi vb.)
    std::vector<std::vector<int>> regions_;         // Karelerin bolge/renk numaralari
    std::vector<std::vector<bool>> solution_;     // Bolumun dogru kedi yerlesimi
    std::vector<std::vector<bool>> wrongCells_;   // Yanlis kedi denenmis (kirmizi/kizgin) kareler

    Texture2D catTexture_{};
    bool catTextureLoaded_{false};
    Texture2D angryCatTexture_{};
    bool angryCatTextureLoaded_{false};

    Sound sweetSounds_[3]{};
    bool sweetLoaded_[3]{false, false, false};
    Sound angryMeowSound_{};
    Sound crossSound_{};
    bool crossLoaded_{false};
    bool angryMeowLoaded_{false};
    std::queue<int> sweetQueue_;
    int activeSweetIndex_{-1};

    int lives_{3};
    int maxLives_{3};
    int placedCats_{0};
    bool solved_{false};
};
