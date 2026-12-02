#pragma once

#include "Grid.hpp"

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <raylib.h>

enum class GamePhase {
Playing,
LevelCleared,
AllLevelsCompleted,
GameOver
};

struct EngineConfig {
int initialLevel{1};
int totalLevels{200};
int initialLives{3};
int hudPosX{240};
int hudPosY{78};
int hudFontSize{20};
std::string clearedText;
std::string completedText;
std::string gameOverText;
};

class GameEngine {
public:
GameEngine(std::unique_ptr<Grid> grid, const EngineConfig& config);
~GameEngine();

GameEngine(const GameEngine&) = delete;
GameEngine& operator=(const GameEngine&) = delete;

void update();
void drawHud() const;

const Grid& grid() const noexcept;
GamePhase phase() const noexcept;
int lives() const noexcept;

private:
void handlePointerInput();
void handleHotkeys();
void advanceToNextLevel();
void resetCurrentAttempt();
void scheduleAsyncValidation();
void runValidationWorker(int expectedGeneration);

std::unique_ptr<Grid> grid_;
EngineConfig config_;
std::vector<CatColor> palette_;
std::size_t activeColorIndex_{0};

int lives_{3};
GamePhase phase_{GamePhase::Playing};
std::atomic<bool> validationPending_{false};
std::atomic<int> generation_{0};
mutable std::mutex stateMutex_;
std::thread workerThread_;
std::atomic<bool> shuttingDown_{false};
};
