#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

namespace retris {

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
    std::vector<sf::Color> blockColors;
};

// Default colors for pieces
inline std::vector<sf::Color> getDefaultColors() {
    return {
        sf::Color::Cyan,    // I
        sf::Color::Yellow,  // O
        sf::Color::Magenta, // T
        sf::Color::Green,   // S
        sf::Color::Red,     // Z
        sf::Color::Blue,    // J
        sf::Color(255, 165, 0) // L (Orange)
    };
}

// Color presets
struct ColorPreset {
    std::string name;
    std::vector<sf::Color> colors;
};

inline std::vector<ColorPreset> getColorPresets() {
    return {
        {"CLASSIC", {
            sf::Color::Cyan,       // I
            sf::Color::Yellow,     // O
            sf::Color::Magenta,    // T
            sf::Color::Green,      // S
            sf::Color::Red,        // Z
            sf::Color::Blue,       // J
            sf::Color(255, 165, 0) // L (Orange)
        }},
        {"PASTEL", {
            sf::Color(128, 205, 232), // I - soft cyan
            sf::Color(255, 243, 176), // O - soft yellow
            sf::Color(216, 160, 216), // T - soft magenta
            sf::Color(176, 224, 144), // S - soft green
            sf::Color(240, 144, 144), // Z - soft red
            sf::Color(144, 176, 240), // J - soft blue
            sf::Color(255, 192, 128)  // L - soft orange
        }},
        {"NEON", {
            sf::Color(0, 255, 255),   // I - electric cyan
            sf::Color(255, 255, 0),   // O - electric yellow
            sf::Color(255, 0, 255),   // T - electric magenta
            sf::Color(0, 255, 64),    // S - electric green
            sf::Color(255, 48, 48),   // Z - electric red
            sf::Color(64, 64, 255),   // J - electric blue
            sf::Color(255, 128, 0)    // L - electric orange
        }},
        {"MONOCHROME", {
            sf::Color(220, 220, 220), // I - light gray
            sf::Color(180, 180, 180), // O
            sf::Color(140, 140, 140), // T
            sf::Color(200, 200, 200), // S
            sf::Color(100, 100, 100), // Z
            sf::Color(160, 160, 160), // J
            sf::Color(120, 120, 120)  // L
        }},
        {"RETRO", {
            sf::Color(155, 188, 15),  // I - lightest
            sf::Color(139, 172, 15),  // O
            sf::Color(48, 98, 48),    // T
            sf::Color(15, 56, 15),    // S
            sf::Color(100, 140, 15),  // Z
            sf::Color(15, 56, 15),    // J
            sf::Color(48, 98, 48)     // L
        }},
        {"OCEAN", {
            sf::Color(0, 200, 200),   // I - teal
            sf::Color(100, 200, 255), // O - sky blue
            sf::Color(0, 128, 200),   // T - ocean blue
            sf::Color(64, 224, 160),  // S - sea green
            sf::Color(200, 80, 80),   // Z - coral
            sf::Color(30, 60, 180),   // J - deep blue
            sf::Color(255, 180, 100)  // L - sand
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
