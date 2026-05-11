#pragma once
#include "Utils.hpp"
#include "Piece.hpp"
#include <vector>

namespace retris {

class Board {
public:
    Board();

    void reset(int trashLines);
    bool isValidMove(const Piece& piece, int dx, int dy) const;
    bool isValidRotation(const Piece& piece, bool clockwise) const;
    void lockPiece(const Piece& piece, const sf::Color& color);
    int clearLines();
    bool isGameOver() const;

    sf::Color getCell(int x, int y) const;
    bool isOccupied(int x, int y) const;

private:
    std::vector<std::vector<sf::Color>> grid_;
    void addTrashLines(int count);
};

} // namespace retris
