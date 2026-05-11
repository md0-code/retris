#include "Renderer.hpp"
#include <cmath>
#include <iostream>
#include <fstream>
#include <sstream>

namespace retris {

namespace {

std::string loadFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Adapt a RetroArch-style .glsl (vertex+fragment) for SFML's fragment-only pipeline.
std::string adaptShaderForSFML(const std::string& raw) {
    // 1. Extract the parameter block (everything before #if defined(VERTEX))
    size_t vertStart = raw.find("#if defined(VERTEX)");
    if (vertStart == std::string::npos) return "";
    std::string params = raw.substr(0, vertStart);

    // Remove #pragma parameter lines (not valid GLSL)
    size_t pos = 0;
    while ((pos = params.find("#pragma parameter", pos)) != std::string::npos) {
        size_t end = params.find('\n', pos);
        params.erase(pos, end - pos + 1);
    }

    // Flatten #ifdef PARAMETER_UNIFORM / #else / #endif to just the #else branch
    pos = 0;
    while ((pos = params.find("#ifdef PARAMETER_UNIFORM", pos)) != std::string::npos) {
        size_t elsePos = params.find("#else", pos);
        size_t endifPos = params.find("#endif", pos);
        if (elsePos != std::string::npos && endifPos != std::string::npos) {
            params.erase(pos, elsePos - pos + 5);
            endifPos = params.find("#endif", pos);
            if (endifPos != std::string::npos) {
                size_t end = params.find('\n', endifPos);
                if (end == std::string::npos) end = params.size() - 1;
                params.erase(endifPos, end - endifPos + 1);
            }
        } else {
            break;
        }
    }

    // 2. Extract the fragment section: from #elif defined(FRAGMENT) to the final #endif
    size_t fragStart = raw.find("#elif defined(FRAGMENT)");
    if (fragStart == std::string::npos) return "";

    fragStart = raw.find('\n', fragStart);
    if (fragStart == std::string::npos) return "";
    fragStart += 1;

    // The shader has a simple structure: one top-level #if/#elif/#endif.
    // The last #endif in the file closes the whole block.
    size_t fragEnd = raw.rfind("#endif");
    if (fragEnd == std::string::npos || fragEnd < fragStart) return "";

    std::string frag = raw.substr(fragStart, fragEnd - fragStart);

    // Remove the TEX0 declaration (we'll use SFML's built-in gl_TexCoord[0] instead)
    pos = frag.find("COMPAT_VARYING vec4 TEX0;");
    if (pos != std::string::npos) {
        size_t end = frag.find('\n', pos);
        frag.erase(pos, end - pos + 1);
    }

    // Replace TEX0 with gl_TexCoord[0] at usage sites
    pos = 0;
    while ((pos = frag.find("TEX0", pos)) != std::string::npos) {
        frag.replace(pos, 4, "gl_TexCoord[0]");
        pos += 14;
    }

    // Replace COMPAT_TEXTURE(source, with texture2D(texture,
    pos = 0;
    while ((pos = frag.find("COMPAT_TEXTURE(source,", pos)) != std::string::npos) {
        frag.replace(pos, 22, "texture2D(texture,");
        pos += 18;
    }

    // Replace sampler2D source with sampler2D texture (SFML default name)
    pos = 0;
    while ((pos = frag.find("sampler2D source", pos)) != std::string::npos) {
        frag.replace(pos, 16, "sampler2D texture");
        pos += 17;
    }

    // Combine: parameters + fragment code
    return params + "\n" + frag;
}

} // anonymous namespace

Renderer::Renderer() : fullscreen_(false), windowedSize_(800, 700), shaderEnabled_(false) {}

bool Renderer::initialize() {
    sf::VideoMode mode = sf::VideoMode::getDesktopMode();
    window_.create(mode, "Retris", sf::Style::Fullscreen);
    window_.setVerticalSyncEnabled(true);
    window_.setKeyRepeatEnabled(false);

    // Try to load the game font first, then fall back to system fonts
    std::vector<std::string> fontPaths = {
        "src/retris.ttf",
        "../../src/retris.ttf",
        "../src/retris.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "C:/Windows/Fonts/tahoma.ttf"
    };

    bool fontLoaded = false;
    for (const auto& path : fontPaths) {
        if (font_.loadFromFile(path)) {
            fontLoaded = true;
            break;
        }
    }

    if (!fontLoaded) {
        std::cerr << "Failed to load any system font." << std::endl;
        return false;
    }

    // Initialize off-screen render target and shader
    if (!initializeShader()) {
        std::cerr << "Shader initialization failed; falling back to no shader." << std::endl;
        shaderEnabled_ = false;
    }

    return true;
}

bool Renderer::initializeShader() {
    sf::Vector2u size = window_.getSize();
    if (!renderTexture_.create(size.x, size.y)) {
        std::cerr << "Failed to create render texture." << std::endl;
        return false;
    }
    renderSprite_.setTexture(renderTexture_.getTexture());

    // Load and adapt shader.glsl at runtime
    // Try multiple relative paths since the working directory may vary
    std::string raw;
    std::vector<std::string> shaderPaths = {
        "src/shader.glsl",
        "../../src/shader.glsl",
        "../src/shader.glsl"
    };
    for (const auto& path : shaderPaths) {
        raw = loadFile(path);
        if (!raw.empty()) break;
    }
    if (raw.empty()) {
        std::cerr << "Failed to load shader.glsl from any known path." << std::endl;
        return false;
    }

    std::string frag = adaptShaderForSFML(raw);
    if (frag.empty()) {
        std::cerr << "Failed to adapt shader.glsl for SFML." << std::endl;
        return false;
    }

    if (!shader_.loadFromMemory(frag, sf::Shader::Fragment)) {
        std::cerr << "Failed to compile adapted shader.glsl" << std::endl;
        return false;
    }

    shader_.setUniform("texture", sf::Shader::CurrentTexture);
    shaderEnabled_ = true;
    return true;
}

void Renderer::shutdown() {
    window_.close();
}

void Renderer::toggleFullscreen() {
    fullscreen_ = !fullscreen_;
    if (fullscreen_) {
        windowedSize_ = window_.getSize();
        sf::VideoMode mode = sf::VideoMode::getDesktopMode();
        window_.create(mode, "Retris", sf::Style::Fullscreen);
    } else {
        window_.create(sf::VideoMode(windowedSize_.x, windowedSize_.y), "Retris", sf::Style::Close | sf::Style::Titlebar);
    }
    window_.setVerticalSyncEnabled(true);
    window_.setKeyRepeatEnabled(false);

    // Recreate render texture to match new window size
    if (shaderEnabled_) {
        sf::Vector2u size = window_.getSize();
        if (!renderTexture_.create(size.x, size.y)) {
            std::cerr << "Failed to recreate render texture after resize." << std::endl;
            shaderEnabled_ = false;
        } else {
            renderSprite_.setTexture(renderTexture_.getTexture(), true);
        }
    }
}

sf::Vector2f Renderer::calculateLayout(float& blockSize, float& boardOffsetX, float& boardOffsetY) {
    sf::Vector2u size = window_.getSize();
    float scale = window_.getView().getSize().x / size.x;

    // Calculate optimal block size to fit everything
    float minMargin = 20.0f;
    float uiWidth = 200.0f; // space for preview, hold, score

    float availableWidth = size.x - 2 * minMargin - uiWidth;
    float availableHeight = size.y - 2 * minMargin;

    blockSize = std::min(availableWidth / BOARD_WIDTH, availableHeight / BOARD_HEIGHT);
    blockSize = std::floor(blockSize); // pixel-perfect rendering

    float boardWidth = blockSize * BOARD_WIDTH;
    float boardHeight = blockSize * BOARD_HEIGHT;

    boardOffsetX = (size.x - boardWidth - uiWidth) / 2 + uiWidth / 2;
    boardOffsetY = (size.y - boardHeight) / 2;

    return sf::Vector2f(size.x, size.y);
}

void Renderer::drawBlock(float x, float y, float size, const sf::Color& color, bool ghost) {
    sf::RectangleShape block(sf::Vector2f(size - 1, size - 1));
    block.setPosition(x, y);
    if (ghost) {
        block.setFillColor(sf::Color(color.r, color.g, color.b, 80));
        block.setOutlineColor(color);
        block.setOutlineThickness(1);
    } else {
        block.setFillColor(color);
        // 3D bevel effect
        sf::RectangleShape highlight(sf::Vector2f(size - 2, 3));
        highlight.setPosition(x + 1, y + 1);
        highlight.setFillColor(sf::Color(255, 255, 255, 80));

        sf::RectangleShape shadow(sf::Vector2f(size - 2, 3));
        shadow.setPosition(x + 1, y + size - 4);
        shadow.setFillColor(sf::Color(0, 0, 0, 80));

        target_->draw(block);
        target_->draw(highlight);
        target_->draw(shadow);
        return;
    }
    target_->draw(block);
}

void Renderer::drawBoard(const Board& board, float offsetX, float offsetY, float blockSize) {
    // Background
    sf::RectangleShape bg(sf::Vector2f(BOARD_WIDTH * blockSize, BOARD_HEIGHT * blockSize));
    bg.setPosition(offsetX, offsetY);
    bg.setFillColor(sf::Color(20, 20, 20));
    bg.setOutlineColor(sf::Color(100, 100, 100));
    bg.setOutlineThickness(2);
    target_->draw(bg);

    // Grid lines
    sf::Color gridColor(50, 50, 50);
    for (int x = 0; x <= BOARD_WIDTH; ++x) {
        sf::Vertex line[] = {
            sf::Vertex(sf::Vector2f(offsetX + x * blockSize, offsetY), gridColor),
            sf::Vertex(sf::Vector2f(offsetX + x * blockSize, offsetY + BOARD_HEIGHT * blockSize), gridColor)
        };
        target_->draw(line, 2, sf::Lines);
    }
    for (int y = 0; y <= BOARD_HEIGHT; ++y) {
        sf::Vertex line[] = {
            sf::Vertex(sf::Vector2f(offsetX, offsetY + y * blockSize), gridColor),
            sf::Vertex(sf::Vector2f(offsetX + BOARD_WIDTH * blockSize, offsetY + y * blockSize), gridColor)
        };
        target_->draw(line, 2, sf::Lines);
    }

    // Blocks
    for (int y = 0; y < BOARD_HEIGHT; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            sf::Color cell = board.getCell(x, y);
            if (cell != sf::Color::Transparent) {
                drawBlock(offsetX + x * blockSize, offsetY + y * blockSize, blockSize, cell);
            }
        }
    }
}

void Renderer::drawPiece(const Piece& piece, float offsetX, float offsetY, float blockSize, const sf::Color& color, bool ghost) {
    const auto& shape = piece.getShape();
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            if (shape[y][x]) {
                drawBlock(
                    offsetX + (piece.getX() + x) * blockSize,
                    offsetY + (piece.getY() + y) * blockSize,
                    blockSize, color, ghost
                );
            }
        }
    }
}

void Renderer::drawGhostPiece(const Game& game, float offsetX, float offsetY, float blockSize) {
    Piece ghost = game.getCurrentPiece();
    while (game.getBoard().isValidMove(ghost, 0, 1)) {
        ghost.move(0, 1);
    }

    int colorIdx = static_cast<int>(ghost.getType());
    sf::Color color = sf::Color::White;
    if (colorIdx >= 0 && colorIdx < static_cast<int>(game.getSettings().blockColors.size())) {
        color = game.getSettings().blockColors[colorIdx];
    }
    drawPiece(ghost, offsetX, offsetY, blockSize, color, true);
}

void Renderer::drawPreview(const std::vector<PieceType>& preview, float offsetX, float offsetY, float blockSize, const std::vector<sf::Color>& colors) {
    float scaleFactor = target_->getSize().y / 1080.0f;
    sf::Text label;
    label.setFont(font_);
    label.setString("NEXT");
    label.setCharacterSize(static_cast<int>(36 * scaleFactor));
    label.setFillColor(sf::Color::White);
    label.setPosition(offsetX, offsetY - 45 * scaleFactor);
    target_->draw(label);

    float yOffset = 0;
    for (size_t i = 0; i < preview.size() && i < PREVIEW_COUNT; ++i) {
        Piece p(preview[i]);
        const auto& shape = p.getShape();
        int colorIdx = static_cast<int>(preview[i]);
        sf::Color color = (colorIdx >= 0 && colorIdx < static_cast<int>(colors.size())) ? colors[colorIdx] : sf::Color::White;

        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (shape[y][x]) {
                    drawBlock(offsetX + x * blockSize * 0.7f, offsetY + yOffset + y * blockSize * 0.7f, blockSize * 0.7f, color);
                }
            }
        }
        yOffset += blockSize * 3.5f;
    }
}

void Renderer::drawHold(PieceType held, bool hasHeld, float offsetX, float offsetY, float blockSize, const std::vector<sf::Color>& colors) {
    float scaleFactor = target_->getSize().y / 1080.0f;
    sf::Text label;
    label.setFont(font_);
    label.setString("HOLD");
    label.setCharacterSize(static_cast<int>(36 * scaleFactor));
    label.setFillColor(sf::Color::White);
    label.setPosition(offsetX, offsetY - 45 * scaleFactor);
    target_->draw(label);

    if (hasHeld && held != PieceType::None) {
        Piece p(held);
        const auto& shape = p.getShape();
        int colorIdx = static_cast<int>(held);
        sf::Color color = (colorIdx >= 0 && colorIdx < static_cast<int>(colors.size())) ? colors[colorIdx] : sf::Color::White;

        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (shape[y][x]) {
                    drawBlock(offsetX + x * blockSize * 0.7f, offsetY + y * blockSize * 0.7f, blockSize * 0.7f, color);
                }
            }
        }
    }
}

void Renderer::drawUI(const Game& game, float offsetX, float offsetY) {
    float scaleFactor = target_->getSize().y / 1080.0f;
    sf::Text text;
    text.setFont(font_);
    text.setFillColor(sf::Color::White);

    auto drawText = [&](const std::string& str, float x, float y, int size) {
        text.setString(str);
        text.setCharacterSize(static_cast<int>(size * scaleFactor));
        text.setPosition(x, y);
        target_->draw(text);
    };

    drawText("SCORE", offsetX, offsetY, 30);
    drawText(std::to_string(game.getScore()), offsetX, offsetY + 38, 42);

    drawText("LEVEL", offsetX, offsetY + 105, 30);
    drawText(std::to_string(game.getLevel()), offsetX, offsetY + 143, 42);

    drawText("LINES", offsetX, offsetY + 210, 30);
    drawText(std::to_string(game.getLinesCleared()), offsetX, offsetY + 248, 42);
}

void Renderer::presentWithShader() {
    if (!shaderEnabled_) return;

    renderTexture_.display();

    sf::Vector2u size = window_.getSize();
    sf::Vector2f sizeF(static_cast<float>(size.x), static_cast<float>(size.y));

    // Set uniforms expected by shader.glsl
    shader_.setUniform("OutputSize", sizeF);
    shader_.setUniform("TextureSize", sizeF);
    shader_.setUniform("InputSize", sizeF);

    window_.clear(sf::Color::Black);
    window_.draw(renderSprite_, &shader_);
}

void Renderer::present() {
    window_.display();
}

void Renderer::renderMenu(const Menu& menu) {
    target_ = shaderEnabled_ ? static_cast<sf::RenderTarget*>(&renderTexture_) : static_cast<sf::RenderTarget*>(&window_);

    if (shaderEnabled_) {
        renderTexture_.clear(sf::Color::Black);
        menu.render(renderTexture_, font_);
        renderTexture_.display();
        presentWithShader();
    } else {
        window_.clear(sf::Color::Black);
        menu.render(window_, font_);
    }
}

void Renderer::renderGame(const Game& game) {
    target_ = shaderEnabled_ ? static_cast<sf::RenderTarget*>(&renderTexture_) : static_cast<sf::RenderTarget*>(&window_);

    target_->clear(sf::Color::Black);

    float blockSize, boardOffsetX, boardOffsetY;
    calculateLayout(blockSize, boardOffsetX, boardOffsetY);

    // Draw board
    drawBoard(game.getBoard(), boardOffsetX, boardOffsetY, blockSize);

    // Draw ghost piece
    if (game.getState() == GameState::Playing) {
        drawGhostPiece(game, boardOffsetX, boardOffsetY, blockSize);
    }

    // Draw current piece
    int colorIdx = static_cast<int>(game.getCurrentPiece().getType());
    sf::Color pieceColor = sf::Color::White;
    if (colorIdx >= 0 && colorIdx < static_cast<int>(game.getSettings().blockColors.size())) {
        pieceColor = game.getSettings().blockColors[colorIdx];
    }
    drawPiece(game.getCurrentPiece(), boardOffsetX, boardOffsetY, blockSize, pieceColor);

    // Draw preview (right side)
    float previewX = boardOffsetX + BOARD_WIDTH * blockSize + 30;
    float previewY = boardOffsetY + 50;
    drawPreview(game.getPreview(), previewX, previewY, blockSize, game.getSettings().blockColors);

    // Draw hold (left side)
    float holdX = boardOffsetX - 150;
    float holdY = boardOffsetY + 50;
    drawHold(game.getHeldPiece(), game.hasHeldPiece(), holdX, holdY, blockSize, game.getSettings().blockColors);

    // Draw UI
    drawUI(game, previewX, boardOffsetY + PREVIEW_COUNT * blockSize * 3.5f + 50);

    if (shaderEnabled_) {
        presentWithShader();
    }
}

void Renderer::renderPause() {
    float scaleFactor = window_.getSize().y / 1080.0f;
    sf::RectangleShape overlay(sf::Vector2f(window_.getSize().x, window_.getSize().y));
    overlay.setFillColor(sf::Color(0, 0, 0, 180));
    target_->draw(overlay);

    sf::Text text;
    text.setFont(font_);
    text.setString("PAUSED");
    text.setCharacterSize(static_cast<int>(96 * scaleFactor));
    text.setFillColor(sf::Color::Yellow);
    text.setStyle(sf::Text::Bold);
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2, bounds.top + bounds.height / 2);
    text.setPosition(window_.getSize().x / 2.0f, window_.getSize().y / 2.0f);
    target_->draw(text);

    text.setString("Press P to resume");
    text.setCharacterSize(static_cast<int>(36 * scaleFactor));
    text.setFillColor(sf::Color::White);
    text.setStyle(sf::Text::Regular);
    bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2, bounds.top + bounds.height / 2);
    text.setPosition(window_.getSize().x / 2.0f, window_.getSize().y / 2.0f + 90 * scaleFactor);
    target_->draw(text);
}

void Renderer::renderGameOver(int score, int level, int lines) {
    float scaleFactor = window_.getSize().y / 1080.0f;
    sf::RectangleShape overlay(sf::Vector2f(window_.getSize().x, window_.getSize().y));
    overlay.setFillColor(sf::Color(0, 0, 0, 200));
    target_->draw(overlay);

    sf::Text text;
    text.setFont(font_);
    text.setString("GAME OVER");
    text.setCharacterSize(static_cast<int>(96 * scaleFactor));
    text.setFillColor(sf::Color::Red);
    text.setStyle(sf::Text::Bold);
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2, bounds.top + bounds.height / 2);
    text.setPosition(window_.getSize().x / 2.0f, window_.getSize().y / 2.0f - 120 * scaleFactor);
    target_->draw(text);

    auto drawCentered = [&](const std::string& str, float y, int size, const sf::Color& color) {
        text.setString(str);
        text.setCharacterSize(static_cast<int>(size * scaleFactor));
        text.setFillColor(color);
        text.setStyle(sf::Text::Regular);
        sf::FloatRect b = text.getLocalBounds();
        text.setOrigin(b.left + b.width / 2, b.top + b.height / 2);
        text.setPosition(window_.getSize().x / 2.0f, y);
        target_->draw(text);
    };

    drawCentered("Score: " + std::to_string(score), window_.getSize().y / 2.0f - 15 * scaleFactor, 48, sf::Color::White);
    drawCentered("Level: " + std::to_string(level), window_.getSize().y / 2.0f + 45 * scaleFactor, 42, sf::Color::White);
    drawCentered("Lines: " + std::to_string(lines), window_.getSize().y / 2.0f + 98 * scaleFactor, 42, sf::Color::White);
    drawCentered("Press ENTER for menu", window_.getSize().y / 2.0f + 180 * scaleFactor, 36, sf::Color::Yellow);
}

} // namespace retris
