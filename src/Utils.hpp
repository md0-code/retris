#pragma once
#include <algorithm>
#include <cmath>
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

// A block's three shades: its face, the lit top edge and the shaded bottom edge. They are the same steps of perceived
// lightness (CIELAB L*) for every colour, so a dark blue and a bright yellow show the same relief. A shade outside the
// displayable colours keeps its lightness and loses saturation; a colour too close to white or black for the steps has
// its face moved inward.
struct BlockShades { Color face, light, dark; };

inline BlockShades computeBlockShades(const Color& c) {
    constexpr float up = 8.0f, down = 14.0f;
    auto linear = [](uint8_t v) { float s = v / 255.0f; return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f); };
    auto encode = [](float v) {
        v = std::clamp(v, 0.0f, 1.0f);
        float s = v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - 0.055f;
        return static_cast<uint8_t>(std::lround(s * 255));
    };
    auto f = [](float t) { return t > 0.008856f ? std::cbrt(t) : 7.787f * t + 16 / 116.0f; };
    auto finv = [](float t) { return t > 0.206893f ? t * t * t : (t - 16 / 116.0f) / 7.787f; };
    const float r = linear(c.r), g = linear(c.g), b = linear(c.b);
    const float fx = f((0.4124f * r + 0.3576f * g + 0.1805f * b) / 0.95047f);
    const float fy = f(0.2126f * r + 0.7152f * g + 0.0722f * b);
    const float fz = f((0.0193f * r + 0.1192f * g + 0.9505f * b) / 1.08883f);
    const float L = 116 * fy - 16, A = 500 * (fx - fy), B = 200 * (fy - fz);
    // Linear RGB of lightness l with the colour's chroma scaled by k; false when it cannot be displayed.
    auto toRgb = [&](float l, float k, float out[3]) {
        const float y = (l + 16) / 116, x = 0.95047f * finv(y + k * A / 500), z = 1.08883f * finv(y - k * B / 200);
        const float yy = finv(y);
        out[0] = 3.2406f * x - 1.5372f * yy - 0.4986f * z;
        out[1] = -0.9689f * x + 1.8758f * yy + 0.0415f * z;
        out[2] = 0.0557f * x - 0.2040f * yy + 1.0570f * z;
        for (int i = 0; i < 3; ++i) if (out[i] < -1e-4f || out[i] > 1 + 1e-4f) return false;
        return true;
    };
    auto shade = [&](float l) {
        float rgb[3], k = 1;
        if (!toRgb(l, 1, rgb)) {
            float lo = 0, hi = 1;
            for (int i = 0; i < 12; ++i) {
                const float mid = (lo + hi) / 2;
                (toRgb(l, mid, rgb) ? lo : hi) = mid;
            }
            k = lo;
        }
        toRgb(l, k, rgb);
        return Color(encode(rgb[0]), encode(rgb[1]), encode(rgb[2]), c.a);
    };
    const float face = std::clamp(L, down, 100 - up);
    return {face == L ? c : shade(face), shade(face + up), shade(face - down)};
}

// The shades of the few colours on screen, remembered (they are drawn for every block of every frame).
inline BlockShades blockShades(const Color& c) {
    struct Entry { uint32_t key; BlockShades shades; };
    static Entry cache[32];
    static int used = 0, next = 0;
    const uint32_t key = uint32_t(c.r) << 24 | uint32_t(c.g) << 16 | uint32_t(c.b) << 8 | c.a;
    for (int i = 0; i < used; ++i) if (cache[i].key == key) return cache[i].shades;
    Entry& slot = cache[used < 32 ? used++ : next++ % 32];
    slot = {key, computeBlockShades(c)};
    return slot.shades;
}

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
