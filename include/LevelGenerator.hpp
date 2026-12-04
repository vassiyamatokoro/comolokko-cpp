#pragma once

#include "Grid.hpp"
#include <memory>
#include <string>

struct GeneratorSessionContext {
std::string activeTag{"default"};
int generatedCount{0};
};

class LevelGenerator {
public:
LevelGenerator() = default;
explicit LevelGenerator(std::shared_ptr<GeneratorSessionContext> sessionCtx);

static std::unique_ptr<LevelGenerator> create(std::shared_ptr<GeneratorSessionContext> sessionCtx = nullptr);
static int gridSizeForLevel(int levelNumber) noexcept;
static LevelData generateLevel(int levelNumber);

LevelData generateWithTracking(int levelNumber);
void bindObserver(const std::shared_ptr<GeneratorSessionContext>& sessionCtx);

private:
std::weak_ptr<GeneratorSessionContext> sessionObserver_;
};
