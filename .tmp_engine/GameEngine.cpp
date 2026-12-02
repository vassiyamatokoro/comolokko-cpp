#include "GameEngine.hpp"

#include <algorithm>
#include <spdlog/spdlog.h>

GameEngine::GameEngine(std::unique_ptr<Grid> grid, const EngineConfig& config)
: grid_(std::move(grid)),
  config_(config),
  lives_(std::max(1, config.initialLives)) {
const int startLvl = std::clamp(config_.initialLevel, 1, std::max(1, config_.totalLevels));
grid_->setLevel(startLvl);
scheduleAsyncValidation();
spdlog::info("GameEngine hazir. Bolum: {}/{}, Can: {}",
             grid_->currentLevel(), grid_->totalLevels(), lives_);
}

GameEngine::~GameEngine() {
shuttingDown_.store(true);
++generation_;
if (workerThread_.joinable()) {
    workerThread_.join();
}
spdlog::info("GameEngine kaynaklari temizlendi.");
}

void GameEngine::scheduleAsyncValidation() {
const int gen = ++generation_;
validationPending_.store(true);
if (workerThread_.joinable()) {
    workerThread_.join();
}
workerThread_ = std::thread(&GameEngine::runValidationWorker, this, gen);
}

void GameEngine::runValidationWorker(int expectedGeneration) {
if (shuttingDown_.load() || !grid_) {
    return;
}
const bool solved = grid_->isSolved();
const bool finalLvl = grid_->isFinalLevel();

if (shuttingDown_.load() || expectedGeneration != generation_.load()) {
    return;
}

std::lock_guard<std::mutex> lock(stateMutex_);
if (phase_ == GamePhase::GameOver) {
    validationPending_.store(false);
    return;
}
if (solved) {
    phase_ = finalLvl ? GamePhase::AllLevelsCompleted : GamePhase::LevelCleared;
    spdlog::info("Arka plan dogrulamasi: Bolum {}/{} cozuldu.",
                 grid_->currentLevel(), grid_->totalLevels());
} else if (phase_ != GamePhase::AllLevelsCompleted) {
    phase_ = GamePhase::Playing;
}
validationPending_.store(false);
}

void GameEngine::handlePointerInput() {
GamePhase currentPhase;
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    currentPhase = phase_;
}
if (currentPhase == GamePhase::AllLevelsCompleted || currentPhase == GamePhase::GameOver) {
    return;
}

const Vector2 mousePos = GetMousePosition();
const auto cellOpt = grid_->screenToCell(mousePos);
if (!cellOpt.has_value()) {
    return;
}

const int r = cellOpt->row;
const int c = cellOpt->col;

if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    if (grid_->getCat(r, c) != CatColor::None) {
        grid_->removeCat(r, c);
        scheduleAsyncValidation();
        return;
    }

    if (grid_->getCell(r, c) != CellState::Blocked) {
        grid_->setCell(r, c, CellState::Blocked);
        spdlog::info("Carpi isareti eklendi: ({}, {})", r, c);
        return;
    }

    const PlaceOutcome outcome = grid_->placeCatAtCell(r, c);
    if (outcome == PlaceOutcome::Valid) {
        scheduleAsyncValidation();
    } else if (outcome == PlaceOutcome::InvalidRule) {
        bool outOfLives = false;
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            lives_ = std::max(0, lives_ - 1);
            spdlog::warn("Kalan can: {}/{}", lives_, config_.initialLives);
            if (lives_ == 0) {
                phase_ = GamePhase::GameOver;
                outOfLives = true;
                spdlog::error("Tum canlar tukendi! Game Over.");
            }
        }
        if (!outOfLives) {
            scheduleAsyncValidation();
        }
    }
} else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
    if (grid_->removeCat(r, c)) {
        scheduleAsyncValidation();
    } else if (grid_->getCell(r, c) == CellState::Blocked) {
        grid_->setCell(r, c, CellState::Empty);
        spdlog::info("Carpi geri alindi: ({}, {})", r, c);
    }
}
}

void GameEngine::resetCurrentAttempt() {
GamePhase currentPhase;
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    currentPhase = phase_;
}

if (currentPhase == GamePhase::AllLevelsCompleted) {
    grid_->setLevel(1);
} else {
    grid_->reset();
}

{
    std::lock_guard<std::mutex> lock(stateMutex_);
    lives_ = std::max(1, config_.initialLives);
    activeColorIndex_ = 0;
    phase_ = GamePhase::Playing;
}
spdlog::info("Bolum ve canlar sifirlandi. Can: {}", lives_);
scheduleAsyncValidation();
}

void GameEngine::advanceToNextLevel() {
const int current = grid_->currentLevel();
const int maxLvl = grid_->totalLevels();
if (current >= maxLvl) {
    std::lock_guard<std::mutex> lock(stateMutex_);
    phase_ = GamePhase::AllLevelsCompleted;
    spdlog::info("Son bolume ({}) ulasildi.", maxLvl);
    return;
}

grid_->setLevel(current + 1);
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    lives_ = std::max(1, config_.initialLives);
    activeColorIndex_ = 0;
    phase_ = GamePhase::Playing;
}
scheduleAsyncValidation();
}

void GameEngine::handleHotkeys() {
if (IsKeyPressed(KEY_R)) {
    resetCurrentAttempt();
} else if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ENTER)) {
    GamePhase currentPhase;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        currentPhase = phase_;
    }
    if (currentPhase == GamePhase::LevelCleared) {
        advanceToNextLevel();
    }
}
}

void GameEngine::update() {
handleHotkeys();
handlePointerInput();
}

void GameEngine::drawHud() const {
const int lvl = grid_->currentLevel();
const int maxLvl = grid_->totalLevels();
const int rCount = grid_->rows();
const int cCount = grid_->cols();

int currentLives;
GamePhase currentPhase;
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    currentLives = lives_;
    currentPhase = phase_;
}

const std::string statusLine =
    "Bolum: " + std::to_string(lvl) + "/" + std::to_string(maxLvl) +
    " | Izgara: " + std::to_string(rCount) + "x" + std::to_string(cCount) +
    " | Can: " + std::to_string(currentLives) + "/" + std::to_string(config_.initialLives) +
    " | Sifirla: [R]";

DrawText(statusLine.c_str(), config_.hudPosX, config_.hudPosY, config_.hudFontSize, DARKGRAY);

const int msgY = config_.hudPosY + config_.hudFontSize + 6;
if (currentPhase == GamePhase::LevelCleared) {
    DrawText(config_.clearedText.c_str(), config_.hudPosX, msgY, config_.hudFontSize, DARKGREEN);
} else if (currentPhase == GamePhase::AllLevelsCompleted) {
    DrawText(config_.completedText.c_str(), config_.hudPosX, msgY, config_.hudFontSize, MAROON);
} else if (currentPhase == GamePhase::GameOver) {
    DrawText(config_.gameOverText.c_str(), config_.hudPosX, msgY, config_.hudFontSize, RED);
}
}

const Grid& GameEngine::grid() const noexcept {
return *grid_;
}

GamePhase GameEngine::phase() const noexcept {
std::lock_guard<std::mutex> lock(stateMutex_);
return phase_;
}

int GameEngine::lives() const noexcept {
std::lock_guard<std::mutex> lock(stateMutex_);
return lives_;
}
