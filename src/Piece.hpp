#pragma once
#include "Utils.hpp"
#include <array>

namespace retris {

class Piece {
public:
    Piece(PieceType type);

    void rotate(bool clockwise);
    void move(int dx, int dy);
    void resetPosition();

    PieceType getType() const { return type_; }
    int getX() const { return x_; }
    int getY() const { return y_; }
    const std::array<std::array<int, 4>, 4>& getShape() const { return shape_; }

    static std::array<std::array<int, 4>, 4> getShapeForType(PieceType type);

private:
    PieceType type_;
    int x_;
    int y_;
    std::array<std::array<int, 4>, 4> shape_;
    int rotation_;
};

} // namespace retris
