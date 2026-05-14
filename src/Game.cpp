#include "Game.hpp"
#include <algorithm>

namespace retris {

Game::Game()
    : heldPiece_(PieceType::None)
    , hasHeldPiece_(false)
    , canHold_(true)
    , state_(GameState::Menu)
    , score_(0)
    , level_(1)
    , totalLinesCleared_(0)
    , dropTimer_(0)
    , dropInterval_(1.0f)
    , rng_(std::random_device{}())
{
}

void Game::start(const GameSettings& settings) {
    settings_ = settings;
    board_.reset(settings.trashLines);
    score_ = 0;
    level_ = settings.startLevel;
    totalLinesCleared_ = 0;
    dropTimer_ = 0;
    dropInterval_ = getDropInterval();
    heldPiece_ = PieceType::None;
    hasHeldPiece_ = false;
    canHold_ = true;
    preview_.clear();

    for (int i = 0; i < PREVIEW_COUNT; ++i) {
        preview_.push_back(getRandomPiece());
    }

    spawnPiece();
    state_ = GameState::Playing;
}

void Game::applySettings(const GameSettings& settings) {
    int currentStartLevel = settings_.startLevel;
    int currentTrashLines = settings_.trashLines;
    settings_ = settings;
    settings_.startLevel = currentStartLevel;
    settings_.trashLines = currentTrashLines;
}

void Game::update(float deltaTime) {
    if (state_ != GameState::Playing) return;

    dropTimer_ += deltaTime;
    if (dropTimer_ >= dropInterval_) {
        dropTimer_ = 0;
        if (board_.isValidMove(*currentPiece_, 0, 1)) {
            currentPiece_->move(0, 1);
        } else {
            lockPieceAndSpawn();
        }
    }
}

void Game::movePiece(int dx, int dy) {
    if (state_ != GameState::Playing) return;
    if (board_.isValidMove(*currentPiece_, dx, dy)) {
        currentPiece_->move(dx, dy);
        if (dy > 0) dropTimer_ = 0;
    }
}

void Game::rotatePiece(bool clockwise) {
    if (state_ != GameState::Playing) return;
    if (board_.isValidRotation(*currentPiece_, clockwise)) {
        currentPiece_->rotate(clockwise);
    }
}

void Game::hardDrop() {
    if (state_ != GameState::Playing) return;
    while (board_.isValidMove(*currentPiece_, 0, 1)) {
        currentPiece_->move(0, 1);
        score_ += 2;
    }
    lockPieceAndSpawn();
    dropTimer_ = 0;
}

void Game::holdPiece() {
    if (state_ != GameState::Playing || !canHold_) return;

    PieceType current = currentPiece_->getType();
    if (hasHeldPiece_) {
        currentPiece_ = std::make_unique<Piece>(heldPiece_);
    } else {
        spawnPiece();
    }
    heldPiece_ = current;
    hasHeldPiece_ = true;
    canHold_ = false;
}

void Game::pause() {
    if (state_ == GameState::Playing) state_ = GameState::Paused;
}

void Game::resume() {
    if (state_ == GameState::Paused) state_ = GameState::Playing;
}

void Game::spawnPiece() {
    if (!preview_.empty()) {
        currentPiece_ = std::make_unique<Piece>(preview_.front());
        preview_.erase(preview_.begin());
        preview_.push_back(getRandomPiece());
    } else {
        currentPiece_ = std::make_unique<Piece>(getRandomPiece());
    }
    canHold_ = true;

    if (!board_.isValidMove(*currentPiece_, 0, 0)) {
        state_ = GameState::GameOver;
    }
}

void Game::updatePreview() {
    while (preview_.size() < static_cast<size_t>(PREVIEW_COUNT)) {
        preview_.push_back(getRandomPiece());
    }
}

PieceType Game::getRandomPiece() {
    std::uniform_int_distribution<int> dis(0, 6);
    static const PieceType types[] = {
        PieceType::I, PieceType::O, PieceType::T,
        PieceType::S, PieceType::Z, PieceType::J, PieceType::L
    };
    return types[dis(rng_)];
}

float Game::getDropInterval() const {
    // Classic Tetris speed curve
    float speeds[] = {
        0.8f, 0.72f, 0.63f, 0.55f, 0.47f,
        0.38f, 0.30f, 0.22f, 0.13f, 0.10f, 0.05f
    };
    int idx = std::min(level_, 10);
    return speeds[idx];
}

void Game::lockPieceAndSpawn() {
    int colorIdx = static_cast<int>(currentPiece_->getType());
    if (colorIdx >= 0 && colorIdx < static_cast<int>(settings_.blockColors.size())) {
        board_.lockPiece(*currentPiece_, settings_.blockColors[colorIdx]);
    } else {
        board_.lockPiece(*currentPiece_, Color::White);
    }

    int lines = board_.clearLines();
    if (lines > 0) {
        // Scoring: 40, 100, 300, 1200 for 1-4 lines, multiplied by level
        static const int lineScores[] = { 0, 40, 100, 300, 1200 };
        score_ += lineScores[lines] * level_;
        totalLinesCleared_ += lines;
        level_ = settings_.startLevel + (totalLinesCleared_ / 10);
        if (level_ > 10) level_ = 10;
        dropInterval_ = getDropInterval();
    }

    if (board_.isGameOver()) {
        state_ = GameState::GameOver;
    } else {
        spawnPiece();
    }
    dropTimer_ = 0;
}

} // namespace retris
