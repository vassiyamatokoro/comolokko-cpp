#pragma once

#include "Grid.hpp"

class LevelGenerator {
public:
    static int gridSizeForLevel(int levelNumber) noexcept;
    static LevelData generateLevel(int levelNumber);
};
