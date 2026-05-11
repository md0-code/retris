#include "Board.hpp"
#include <random>

namespace retris {

Board::Board() : grid_(BOARD_HEIGHT, std::vector<sf::Color>(BOARD_WIDTH, sf::Color::Transparent)) {}

void Board::reset(int trashLines) {
    grid_ = std::vector<std::vector<sf::Color>>(BOARD_HEIGHT, std::vector<sf::Color>(BOARD_WIDTH, sf::Color::Transparent));
    if (trashLines > 0) {
        addTrashLines(trashLines);
    }
}

void Board::addTrashLines(int count) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, BOARD_WIDTH - 1);

    for (int i = 0; i < count && i < BOARD_HEIGHT; ++i) {
        int gap = dis(gen);
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            if (x != gap) {
                grid_[BOARD_HEIGHT - 1 - i][x] = sf::Color(100, 100, 100);
            }
        }
    }
}

bool Board::isValidMove(const Piece& piece, int dx, int dy) const {
    const auto& shape = piece.getShape();
    int px = piece.getX() + dx;
    int py = piece.getY() + dy;

    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            if (shape[y][x]) {
                int nx = px + x;
                int ny = py + y;
                if (nx < 0 || nx >= BOARD_WIDTH || ny >= BOARD_HEIGHT) return false;
                if (ny >= 0 && grid_[ny][nx] != sf::Color::Transparent) return false;
            }
        }
    }
    return true;
}

bool Board::isValidRotation(const Piece& piece, bool clockwise) const {
    auto shape = piece.getShape();
    std::array<std::array<int, 4>, 4> rotated = {};
    if (clockwise) {
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                rotated[x][3 - y] = shape[y][x];
    } else {
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                rotated[3 - x][y] = shape[y][x];
    }

    int px = piece.getX();
    int py = piece.getY();
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            if (rotated[y][x]) {
                int nx = px + x;
                int ny = py + y;
                if (nx < 0 || nx >= BOARD_WIDTH || ny >= BOARD_HEIGHT) return false;
                if (ny >= 0 && grid_[ny][nx] != sf::Color::Transparent) return false;
            }
        }
    }
    return true;
}

void Board::lockPiece(const Piece& piece, const sf::Color& color) {
    const auto& shape = piece.getShape();
    int px = piece.getX();
    int py = piece.getY();
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            if (shape[y][x] && py + y >= 0) {
                grid_[py + y][px + x] = color;
            }
        }
    }
}

int Board::clearLines() {
    int linesCleared = 0;
    for (int y = BOARD_HEIGHT - 1; y >= 0; --y) {
        bool full = true;
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            if (grid_[y][x] == sf::Color::Transparent) {
                full = false;
                break;
            }
        }
        if (full) {
            grid_.erase(grid_.begin() + y);
            grid_.insert(grid_.begin(), std::vector<sf::Color>(BOARD_WIDTH, sf::Color::Transparent));
            ++linesCleared;
            ++y; // recheck this row
        }
    }
    return linesCleared;
}

bool Board::isGameOver() const {
    for (int x = 0; x < BOARD_WIDTH; ++x) {
        if (grid_[0][x] != sf::Color::Transparent) return true;
    }
    return false;
}

sf::Color Board::getCell(int x, int y) const {
    if (x < 0 || x >= BOARD_WIDTH || y < 0 || y >= BOARD_HEIGHT) return sf::Color::Transparent;
    return grid_[y][x];
}

bool Board::isOccupied(int x, int y) const {
    if (x < 0 || x >= BOARD_WIDTH || y < 0 || y >= BOARD_HEIGHT) return true;
    return grid_[y][x] != sf::Color::Transparent;
}

} // namespace retris
