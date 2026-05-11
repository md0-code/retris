#pragma once
#include "Game.hpp"
#include "Menu.hpp"
#include <SFML/Graphics.hpp>

namespace retris {

class Renderer {
public:
    Renderer();
    bool initialize();
    void shutdown();

    void toggleFullscreen();
    bool isFullscreen() const { return fullscreen_; }
    sf::RenderWindow& getWindow() { return window_; }

    void renderMenu(const Menu& menu);
    void renderGame(const Game& game);
    void renderPause();
    void renderGameOver(int score, int level, int lines);

    // Call once per frame after all rendering is done
    void present();

    bool isShaderEnabled() const { return shaderEnabled_; }
    void setShaderEnabled(bool enabled) { shaderEnabled_ = enabled; }

private:
    sf::RenderWindow window_;
    sf::Font font_;
    bool fullscreen_;
    sf::Vector2u windowedSize_;

    // Off-screen rendering for post-processing shader
    sf::RenderTexture renderTexture_;
    sf::Sprite renderSprite_;
    sf::Shader shader_;
    bool shaderEnabled_;

    // Active render target (window or render texture)
    sf::RenderTarget* target_;

    bool initializeShader();
    void presentWithShader();

    void drawBlock(float x, float y, float size, const sf::Color& color, bool ghost = false);
    void drawBoard(const Board& board, float offsetX, float offsetY, float blockSize);
    void drawPiece(const Piece& piece, float offsetX, float offsetY, float blockSize, const sf::Color& color, bool ghost = false);
    void drawGhostPiece(const Game& game, float offsetX, float offsetY, float blockSize);
    void drawPreview(const std::vector<PieceType>& preview, float offsetX, float offsetY, float blockSize, const std::vector<sf::Color>& colors);
    void drawHold(PieceType held, bool hasHeld, float offsetX, float offsetY, float blockSize, const std::vector<sf::Color>& colors);
    void drawUI(const Game& game, float offsetX, float offsetY);

    sf::Vector2f calculateLayout(float& blockSize, float& boardOffsetX, float& boardOffsetY);
};

} // namespace retris
