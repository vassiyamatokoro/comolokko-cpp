#pragma once

// Bolum ve bulmaca uretiminden sorumlu LevelGenerator sinifini ve
// oturum takip/gozlemci yapisini tanimlayan baslik dosyasi.
#include "Grid.hpp"
#include <memory>
#include <string>

// Uretim oturumu bilgisini (aktif etiket ve uretilen bolum sayisi) tutar
struct GeneratorSessionContext {
std::string activeTag{"default"};
int generatedCount{0};
};

// Bolum numarasına gore tahta boyutunu ve tek cozumlu bulmaca verisini uretir
class LevelGenerator {
public:
LevelGenerator() = default;
explicit LevelGenerator(std::shared_ptr<GeneratorSessionContext> sessionCtx);

// Uretici ornegi olusturur, bolum boyutunu hesaplar ve bolum verisi uretir
static std::unique_ptr<LevelGenerator> create(std::shared_ptr<GeneratorSessionContext> sessionCtx = nullptr);
static int gridSizeForLevel(int levelNumber) noexcept;
static LevelData generateLevel(int levelNumber);

// Sayac guncelleyerek bolum uretir ve gozlemci (sessionCtx) baglar
LevelData generateWithTracking(int levelNumber);
void bindObserver(const std::shared_ptr<GeneratorSessionContext>& sessionCtx);

private:
// Dongusel sahiplik (cycle) olusmamasi icin oturumu zayif isaretci (weak_ptr) ile izler
std::weak_ptr<GeneratorSessionContext> sessionObserver_;
};
