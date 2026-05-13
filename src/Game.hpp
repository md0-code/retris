#pragma once
#include "Board.hpp"
#include "Piece.hpp"
#include "Utils.hpp"
#include <memory>
#include <queue>
#include <random>

namespace retris {

class Game {
public:
    Game();

    void start(const GameSettings& settings);
    void applySettings(const GameSettings& settings);
    void update(float deltaTime);
    void movePiece(int dx, int dy);
    void rotatePiece(bool clockwise);
    void hardDrop();
    void holdPiece();
    void pause();
    void resume();

    GameState getState() const { return state_; }
    const Board& getBoard() const { return board_; }
    const Piece& getCurrentPiece() const { return *currentPiece_; }
    const std::vector<PieceType>& getPreview() const { return preview_; }
    PieceType getHeldPiece() const { return heldPiece_; }
    bool hasHeldPiece() const { return hasHeldPiece_; }
    int getScore() const { return score_; }
    int getLevel() const { return level_; }
    int getLinesCleared() const { return totalLinesCleared_; }
    const GameSettings& getSettings() const { return settings_; }

private:
    Board board_;
    std::unique_ptr<Piece> currentPiece_;
    std::vector<PieceType> preview_;
    PieceType heldPiece_;
    bool hasHeldPiece_;
    bool canHold_;
    GameState state_;
    GameSettings settings_;
    int score_;
    int level_;
    int totalLinesCleared_;
    float dropTimer_;
    float dropInterval_;
    std::mt19937 rng_;

    void spawnPiece();
    void updatePreview();
    PieceType getRandomPiece();
    float getDropInterval() const;
    void lockPieceAndSpawn();
};

} // namespace retris
