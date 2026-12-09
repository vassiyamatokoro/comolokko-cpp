// Bu dosya, her bolum icin kurallara uygun kedi dizilimini (solution)
// ve bitisik renk bolgelerini (regions) sifirdan ureten algoritmayi icerir.
#include "LevelGenerator.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <numeric>
#include <queue>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

namespace {

// 4 yonlu komsuluk (asagi, yukari, sag, sol) icin yon listesi
constexpr std::array<std::pair<int, int>, 4> kDirs4{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};

// Onceki satirlarla karsilastirip ayni sutunda veya yatay/dikey/capraz komsuda kedi var mi bakar
bool isSafePlacement(int n, const std::vector<int>& placedColByRow, int row, int col) {
    for (int prevRow = 0; prevRow < row; ++prevRow) {
        const int prevCol = placedColByRow[static_cast<std::size_t>(prevRow)];
        if (prevCol == col) {
            return false; // Ayni sutunda ikinci kedi olamaz
        }
        if (std::abs(prevRow - row) <= 1 && std::abs(prevCol - col) <= 1) {
            return false; // Komsu veya capraz karelerde kediler birbirine degemez
        }
    }
    return true;
}

// 1. Adim: Satir satir ilerleyip kurallara uygun rastgele bir kedi dizilimi bulur
bool findRandomSolution(int n, int row, std::mt19937& rng,
                        std::vector<int>& placedColByRow, std::vector<bool>& usedCol) {
    if (row == n) {
        return true; // Tum satirlara 1'er kedi basariyla yerlesti
    }

    std::vector<int> cols(static_cast<std::size_t>(n));
    std::iota(cols.begin(), cols.end(), 0);
    std::shuffle(cols.begin(), cols.end(), rng); // Sutunlari rastgele sirala

    for (int col : cols) {
        const std::size_t sc = static_cast<std::size_t>(col);
        if (!usedCol[sc] && isSafePlacement(n, placedColByRow, row, col)) {
            usedCol[sc] = true;
            placedColByRow[static_cast<std::size_t>(row)] = col;
            if (findRandomSolution(n, row + 1, rng, placedColByRow, usedCol)) {
                return true;
            }
            // Cikmaza girilirse hamleyi geri al (backtracking)
            usedCol[sc] = false;
            placedColByRow[static_cast<std::size_t>(row)] = -1;
        }
    }
    return false;
}

// Verilen bolge haritasinda kurallara uyan gecerli dizilimleri arar (limit kadar toplar)
void collectSolutionsDfs(int n, int row, const std::vector<std::vector<int>>& regions,
                         std::vector<bool>& usedCol, std::vector<bool>& usedRegion,
                         std::vector<int>& placedColByRow,
                         std::vector<std::vector<int>>& outSolutions, int limit) {
    if (static_cast<int>(outSolutions.size()) >= limit) {
        return;
    }
    if (row == n) {
        outSolutions.push_back(placedColByRow);
        return;
    }

    const std::size_t sr = static_cast<std::size_t>(row);
    for (int col = 0; col < n; ++col) {
        const std::size_t sc = static_cast<std::size_t>(col);
        if (usedCol[sc]) {
            continue;
        }
        const int reg = regions[sr][sc];
        if (reg < 0 || reg >= n || usedRegion[static_cast<std::size_t>(reg)]) {
            continue; // Her bolgede en fazla 1 kedi olabilir
        }
        if (!isSafePlacement(n, placedColByRow, row, col)) {
            continue;
        }

        usedCol[sc] = true;
        usedRegion[static_cast<std::size_t>(reg)] = true;
        placedColByRow[sr] = col;

        collectSolutionsDfs(n, row + 1, regions, usedCol, usedRegion, placedColByRow, outSolutions, limit);

        placedColByRow[sr] = -1;
        usedRegion[static_cast<std::size_t>(reg)] = false;
        usedCol[sc] = false;

        if (static_cast<int>(outSolutions.size()) >= limit) {
            return;
        }
    }
}

// Bolge haritasinin tek cozumlu olup olmadigini anlamak icin cozum listesi dondurur
std::vector<std::vector<int>> findSolutions(int n, const std::vector<std::vector<int>>& regions, int limit = 2) {
    std::vector<bool> usedCol(static_cast<std::size_t>(n), false);
    std::vector<bool> usedRegion(static_cast<std::size_t>(n), false);
    std::vector<int> placedColByRow(static_cast<std::size_t>(n), -1);
    std::vector<std::vector<int>> solutions;
    collectSolutionsDfs(n, 0, regions, usedCol, usedRegion, placedColByRow, solutions, limit);
    return solutions;
}

// Belirli bir bolgenin kopuk parcalara ayrilmadan tek parca (4-komsu bitisik) oldugunu kontrol eder
bool isRegionConnected(int n, const std::vector<std::vector<int>>& regions, int regId) {
    std::vector<std::pair<int, int>> cells;
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (regions[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] == regId) {
                cells.emplace_back(r, c);
            }
        }
    }
    if (cells.size() <= 1) {
        return true;
    }

    std::vector<std::vector<bool>> visited(
        static_cast<std::size_t>(n), std::vector<bool>(static_cast<std::size_t>(n), false));
    std::queue<std::pair<int, int>> q;
    q.push(cells.front());
    visited[static_cast<std::size_t>(cells.front().first)][static_cast<std::size_t>(cells.front().second)] = true;

    int seen = 0;
    while (!q.empty()) {
        const auto [r, c] = q.front();
        q.pop();
        ++seen;
        for (const auto& [dr, dc] : kDirs4) {
            const int nr = r + dr;
            const int nc = c + dc;
            if (nr >= 0 && nr < n && nc >= 0 && nc < n) {
                const std::size_t snr = static_cast<std::size_t>(nr);
                const std::size_t snc = static_cast<std::size_t>(nc);
                if (!visited[snr][snc] && regions[snr][snc] == regId) {
                    visited[snr][snc] = true;
                    q.emplace(nr, nc);
                }
            }
        }
    }
    return seen == static_cast<int>(cells.size());
}

// Tum renk/bolgelerin kopukluk icermedigini dogrular
bool areAllRegionsConnected(int n, const std::vector<std::vector<int>>& regions) {
    for (int regId = 0; regId < n; ++regId) {
        if (!isRegionConnected(n, regions, regId)) {
            return false;
        }
    }
    return true;
}

// Tek hucrelik bolge sayisini en fazla 1 ile sinirlar
bool hasAtMostOneSingleCellRegion(int n, const std::vector<std::vector<int>>& regions) {
    std::vector<int> counts(static_cast<std::size_t>(n), 0);
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            const int reg = regions[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
            if (reg >= 0 && reg < n) {
                ++counts[static_cast<std::size_t>(reg)];
            }
        }
    }

    int singleCellRegions = 0;
    for (int cnt : counts) {
        if (cnt == 1) {
            ++singleCellRegions;
            if (singleCellRegions > 1) {
                return false;
            }
        }
    }
    return true;
}

// 2. Adim: Her kedinin oldugu kareyi 1 bolge/renk yapip tum izgarayi bitisik sekilde buyutur
std::vector<std::vector<int>> growConnectedPartition(
    int n, const std::vector<int>& targetCols, std::mt19937& rng) {
    std::vector<std::vector<int>> regions(
        static_cast<std::size_t>(n), std::vector<int>(static_cast<std::size_t>(n), -1));

    for (int r = 0; r < n; ++r) {
        regions[static_cast<std::size_t>(r)][static_cast<std::size_t>(targetCols[static_cast<std::size_t>(r)])] = r;
    }

    std::vector<int> weights(static_cast<std::size_t>(n), 1);
    std::uniform_int_distribution<int> weightDist(1, 7);
    for (int i = 0; i < n; ++i) {
        weights[static_cast<std::size_t>(i)] = weightDist(rng);
    }

    while (true) {
        std::vector<std::tuple<int, int, int>> frontier;
        for (int r = 0; r < n; ++r) {
            for (int c = 0; c < n; ++c) {
                const int reg = regions[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
                if (reg == -1) {
                    continue;
                }
                for (const auto& [dr, dc] : kDirs4) {
                    const int nr = r + dr;
                    const int nc = c + dc;
                    if (nr >= 0 && nr < n && nc >= 0 && nc < n &&
                        regions[static_cast<std::size_t>(nr)][static_cast<std::size_t>(nc)] == -1) {
                        for (int w = 0; w < weights[static_cast<std::size_t>(reg)]; ++w) {
                            frontier.emplace_back(nr, nc, reg);
                        }
                    }
                }
            }
        }

        if (frontier.empty()) {
            break;
        }

        std::uniform_int_distribution<std::size_t> pickDist(0, frontier.size() - 1);
        const auto [nr, nc, reg] = frontier[pickDist(rng)];
        regions[static_cast<std::size_t>(nr)][static_cast<std::size_t>(nc)] = reg;
    }

    return regions;
}

// 3. Adim: Birden fazla gecerli cozum cikarsa alternatif cozumu bozarak tek cozume indirir
bool refineToUniqueSolution(int n, const std::vector<int>& targetCols,
                            std::vector<std::vector<int>>& regions, std::mt19937& rng) {
    for (int step = 0; step < n * n * 4; ++step) {
        auto sols = findSolutions(n, regions, 2);
        if (sols.size() == 1 && sols[0] == targetCols) {
            return areAllRegionsConnected(n, regions);
        }
        if (sols.empty()) {
            return false;
        }

        // Hedef dizilim disindaki alternatif cozumu bul
        const std::vector<int>& alt = (sols[0] == targetCols) ? sols[1] : sols[0];

        // Alternatif cozumun kullandigi ama hedef kedi olmayan hucreleri topla
        std::vector<int> diffRows;
        for (int r = 0; r < n; ++r) {
            if (alt[static_cast<std::size_t>(r)] != targetCols[static_cast<std::size_t>(r)]) {
                diffRows.push_back(r);
            }
        }
        std::shuffle(diffRows.begin(), diffRows.end(), rng);

        bool changed = false;
        for (int r : diffRows) {
            const int c = alt[static_cast<std::size_t>(r)];
            const std::size_t sr = static_cast<std::size_t>(r);
            const std::size_t sc = static_cast<std::size_t>(c);
            const int oldReg = regions[sr][sc];

            // Bu hucreyi 4-komsu oldugu baska bir bolgeye aktar (kopukluk yaratmadan)
            std::vector<int> neighborRegs;
            for (const auto& [dr, dc] : kDirs4) {
                const int nr = r + dr;
                const int nc = c + dc;
                if (nr >= 0 && nr < n && nc >= 0 && nc < n) {
                    const int nReg = regions[static_cast<std::size_t>(nr)][static_cast<std::size_t>(nc)];
                    if (nReg != oldReg) {
                        neighborRegs.push_back(nReg);
                    }
                }
            }
            std::shuffle(neighborRegs.begin(), neighborRegs.end(), rng);

            for (int newReg : neighborRegs) {
                regions[sr][sc] = newReg;
                if (isRegionConnected(n, regions, oldReg) && isRegionConnected(n, regions, newReg)) {
                    changed = true;
                    break;
                }
                regions[sr][sc] = oldReg;
            }
            if (changed) {
                break;
            }
        }

        if (!changed) {
            return false;
        }
    }

    auto finalSols = findSolutions(n, regions, 2);
    return finalSols.size() == 1 && finalSols[0] == targetCols && areAllRegionsConnected(n, regions);
}

} // namespace

LevelGenerator::LevelGenerator(std::shared_ptr<GeneratorSessionContext> sessionCtx)
: sessionObserver_(sessionCtx) {}

std::unique_ptr<LevelGenerator> LevelGenerator::create(std::shared_ptr<GeneratorSessionContext> sessionCtx) {
return std::make_unique<LevelGenerator>(std::move(sessionCtx));
}

void LevelGenerator::bindObserver(const std::shared_ptr<GeneratorSessionContext>& sessionCtx) {
sessionObserver_ = sessionCtx;
}

LevelData LevelGenerator::generateWithTracking(int levelNumber) {
if (auto ctx = sessionObserver_.lock()) {
    ++ctx->generatedCount;
}
return generateLevel(levelNumber);
}

// Bolum numarasina gore tahta boyutunu 6x6'dan 12x12'ye kademeli buyutur
int LevelGenerator::gridSizeForLevel(int levelNumber) noexcept {
    const int clampedLevel = (levelNumber < 1) ? 1 : ((levelNumber > 200) ? 200 : levelNumber);
    const int steps = (clampedLevel - 1) / 5;
    const int size = 6 + steps;
    return (size > 12) ? 12 : size;
}

// Verilen bolum numarasi icin tek cozumlu ve bitisik bolgeli bolum verisini uretir
LevelData LevelGenerator::generateLevel(int levelNumber) {
    const int clampedLevel = (levelNumber < 1) ? 1 : ((levelNumber > 200) ? 200 : levelNumber);
    const int n = gridSizeForLevel(clampedLevel);

    LevelData data;
    data.levelNumber = clampedLevel;
    data.size = n;
    data.solution.assign(static_cast<std::size_t>(n), std::vector<bool>(static_cast<std::size_t>(n), false));

    // Bolum numarasina bagli sabit seed: ayni bolum her zaman ayni duzeni uretir
    std::mt19937 rng(static_cast<unsigned int>(clampedLevel * 104729 + 7919));

    // 1. Adim: Kedi dizilimini basta olustur
    std::vector<int> targetCols(static_cast<std::size_t>(n), -1);
    std::vector<bool> usedCol(static_cast<std::size_t>(n), false);
    findRandomSolution(n, 0, rng, targetCols, usedCol);

    for (int r = 0; r < n; ++r) {
        const int c = targetCols[static_cast<std::size_t>(r)];
        data.solution[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = true;
    }

    // 2 & 3. Adim: Tek cozumlu ve tum bolgeleri bitisik harita bulmak icin en fazla 2000 deneme yap
    std::vector<std::vector<int>> chosenRegions;
    for (int attempt = 0; attempt < 2000; ++attempt) {
        auto candidate = growConnectedPartition(n, targetCols, rng);
        if (!refineToUniqueSolution(n, targetCols, candidate, rng)) {
            continue;
        }
        if (!areAllRegionsConnected(n, candidate)) {
            continue;
        }
        if (attempt < 1200 && !hasAtMostOneSingleCellRegion(n, candidate)) {
            continue;
        }
        chosenRegions = std::move(candidate);
        break;
    }

    // Son guvence: 2000 denemede kosul saglanmazsa her satiri kendi rengi yapan yedek plan
    if (chosenRegions.empty()) {
        chosenRegions.assign(static_cast<std::size_t>(n), std::vector<int>(static_cast<std::size_t>(n), 0));
        for (int r = 0; r < n; ++r) {
            for (int c = 0; c < n; ++c) {
                chosenRegions[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = r;
            }
        }
    }

    data.regions = std::move(chosenRegions);
    return data;
}
