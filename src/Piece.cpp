#include "Piece.hpp"

namespace retris {

Piece::Piece(PieceType type) : type_(type), x_(BOARD_WIDTH / 2 - 2), y_(0), rotation_(0) {
    shape_ = getShapeForType(type);
}

std::array<std::array<int, 4>, 4> Piece::getShapeForType(PieceType type) {
    switch (type) {
        case PieceType::I:
            return {{
                {0, 0, 0, 0},
                {1, 1, 1, 1},
                {0, 0, 0, 0},
                {0, 0, 0, 0}
            }};
        case PieceType::O:
            return {{
                {0, 0, 0, 0},
                {0, 1, 1, 0},
                {0, 1, 1, 0},
                {0, 0, 0, 0}
            }};
        case PieceType::T:
            return {{
                {0, 0, 0, 0},
                {1, 1, 1, 0},
                {0, 1, 0, 0},
                {0, 0, 0, 0}
            }};
        case PieceType::S:
            return {{
                {0, 0, 0, 0},
                {0, 1, 1, 0},
                {1, 1, 0, 0},
                {0, 0, 0, 0}
            }};
        case PieceType::Z:
            return {{
                {0, 0, 0, 0},
                {1, 1, 0, 0},
                {0, 1, 1, 0},
                {0, 0, 0, 0}
            }};
        case PieceType::J:
            return {{
                {0, 0, 0, 0},
                {1, 1, 1, 0},
                {0, 0, 1, 0},
                {0, 0, 0, 0}
            }};
        case PieceType::L:
            return {{
                {0, 0, 0, 0},
                {1, 1, 1, 0},
                {1, 0, 0, 0},
                {0, 0, 0, 0}
            }};
        default:
            return {{
                {0, 0, 0, 0},
                {0, 0, 0, 0},
                {0, 0, 0, 0},
                {0, 0, 0, 0}
            }};
    }
}

void Piece::rotate(bool clockwise) {
    std::array<std::array<int, 4>, 4> rotated = {};
    if (clockwise) {
        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                rotated[x][3 - y] = shape_[y][x];
            }
        }
    } else {
        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                rotated[3 - x][y] = shape_[y][x];
            }
        }
    }
    shape_ = rotated;
    rotation_ = (rotation_ + (clockwise ? 1 : 3)) % 4;
}

void Piece::move(int dx, int dy) {
    x_ += dx;
    y_ += dy;
}

void Piece::resetPosition() {
    x_ = BOARD_WIDTH / 2 - 2;
    y_ = 0;
}

} // namespace retris
