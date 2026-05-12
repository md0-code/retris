#pragma once
#include <cstdint>
#include <vector>
#include <string>

namespace retris {

// Simple color struct to replace sf::Color
struct Color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;

    Color() : r(0), g(0), b(0), a(255) {}
    Color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255)
        : r(red), g(green), b(blue), a(alpha) {}

    bool operator==(const Color& other) const {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }
    bool operator!=(const Color& other) const {
        return !(*this == other);
    }

    static const Color Transparent;
    static const Color Black;
    static const Color White;
    static const Color Red;
    static const Color Green;
    static const Color Blue;
    static const Color Yellow;
    static const Color Cyan;
    static const Color Magenta;
};

inline const Color Color::Transparent(0, 0, 0, 0);
inline const Color Color::Black(0, 0, 0);
inline const Color Color::White(255, 255, 255);
inline const Color Color::Red(255, 0, 0);
inline const Color Color::Green(0, 255, 0);
inline const Color Color::Blue(0, 0, 255);
inline const Color Color::Yellow(255, 255, 0);
inline const Color Color::Cyan(0, 255, 255);
inline const Color Color::Magenta(255, 0, 255);

// Game constants
constexpr int BOARD_WIDTH = 10;
constexpr int BOARD_HEIGHT = 20;
constexpr int BLOCK_SIZE = 30;
constexpr int PREVIEW_COUNT = 3;

// Tetromino types
enum class PieceType { I, O, T, S, Z, J, L, None };

// Game states
enum class GameState { Menu, Playing, Paused, GameOver };

// Menu options
struct GameSettings {
    int startLevel = 1;
    int trashLines = 0;
    float repeatDelay = 0.17f;
    float repeatInterval = 0.03f;
    bool shaderEnabled = true;
    std::vector<Color> blockColors;
};

// Default colors for pieces
inline std::vector<Color> getDefaultColors() {
    return {
        Color::Cyan,    // I
        Color::Yellow,  // O
        Color::Magenta, // T
        Color::Green,   // S
        Color::Red,     // Z
        Color::Blue,    // J
        Color(255, 165, 0) // L (Orange)
    };
}

// Color presets
struct ColorPreset {
    std::string name;
    std::vector<Color> colors;
};

inline std::vector<ColorPreset> getColorPresets() {
    return {
        {"CLASSIC", {
            Color::Cyan,       // I
            Color::Yellow,     // O
            Color::Magenta,    // T
            Color::Green,      // S
            Color::Red,        // Z
            Color::Blue,       // J
            Color(255, 165, 0) // L (Orange)
        }},
        {"MONOCHROME", {
            Color(220, 220, 220), // I - light gray
            Color(180, 180, 180), // O
            Color(140, 140, 140), // T
            Color(200, 200, 200), // S
            Color(100, 100, 100), // Z
            Color(160, 160, 160), // J
            Color(120, 120, 120)  // L
        }},
        {"AMBER", {
            Color(255, 176, 0),   // I - bright amber
            Color(255, 160, 0),   // O
            Color(255, 144, 0),   // T
            Color(255, 192, 0),   // S
            Color(255, 128, 0),   // Z
            Color(255, 208, 0),   // J
            Color(255, 112, 0)    // L
        }},
        {"PHOSPHOR GREEN", {
            Color(51, 255, 51),   // I - bright green
            Color(0, 255, 0),     // O
            Color(0, 200, 0),     // T
            Color(100, 255, 100), // S
            Color(0, 150, 0),     // Z
            Color(80, 255, 80),   // J
            Color(0, 180, 0)      // L
        }}
    };
}

inline std::string pieceTypeToString(PieceType type) {
    switch (type) {
        case PieceType::I: return "I";
        case PieceType::O: return "O";
        case PieceType::T: return "T";
        case PieceType::S: return "S";
        case PieceType::Z: return "Z";
        case PieceType::J: return "J";
        case PieceType::L: return "L";
        default: return "?";
    }
}

} // namespace retris
