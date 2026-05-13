#pragma once
#include "Game.hpp"
#include "Menu.hpp"
#include <SDL.h>
#include <SDL_ttf.h>
#ifdef _WIN32
#include <windows.h>
#endif
#ifndef RETRIS_SOFTWARE_RENDERER
#include <GL/gl.h>
#endif

namespace retris {

class Renderer {
public:
    Renderer();
    bool initialize();
    void shutdown();

    void toggleFullscreen();
    bool isFullscreen() const { return fullscreen_; }
    SDL_Window* getWindow() { return window_; }

    void renderMenu(const Menu& menu);
    void renderGame(const Game& game);
    void renderPause();
    void renderGameOver(int score, int level, int lines);

    void present();

    bool isShaderEnabled() const { return shaderEnabled_; }
    void setShaderEnabled(bool enabled);

    // Public drawing primitives for Menu and internal use
    void drawText(const std::string& text, float x, float y, int size, const Color& color, bool centerX = false, bool centerY = false, bool bold = false);
    void drawRect(float x, float y, float w, float h, const Color& color, bool fill = true);
    void drawLine(float x1, float y1, float x2, float y2, const Color& color);
    void measureText(const std::string& text, int size, bool bold, int& outW, int& outH);

private:
    SDL_Window* window_;
#ifdef RETRIS_SOFTWARE_RENDERER
    SDL_Renderer* renderer_;
#else
    SDL_GLContext glContext_;
#endif
    TTF_Font* font_;
    bool fullscreen_;
    int windowedWidth_;
    int windowedHeight_;
    int currentWidth_;
    int currentHeight_;

#ifdef RETRIS_MIYOO_ALLIUM
    int fbDevice_;
#endif

#ifndef RETRIS_SOFTWARE_RENDERER
    bool shaderEnabled_;
    GLuint shaderProgram_;
    GLuint screenTexture_;
    GLuint framebuffer_;
    bool renderTargetReady_;
#else
    bool shaderEnabled_;
#endif

    bool loadFont();
#ifndef RETRIS_SOFTWARE_RENDERER
    bool compileShader();
    std::string buildFragmentShaderSource(const std::string& raw);
    bool recreateRenderTarget(int w, int h);
    void bindRenderTarget();
    void presentWithShader();
    void presentTexture();

    void setupOrtho(int w, int h);
#endif
    void drawBlock(float x, float y, float size, const Color& color, bool ghost = false);
    void drawBoard(const Board& board, float offsetX, float offsetY, float blockSize);
    void drawPiece(const Piece& piece, float offsetX, float offsetY, float blockSize, const Color& color, bool ghost = false);
    void drawGhostPiece(const Game& game, float offsetX, float offsetY, float blockSize);
    void drawPreview(const std::vector<PieceType>& preview, float offsetX, float offsetY, float blockSize, const std::vector<Color>& colors);
    void drawHold(PieceType held, bool hasHeld, float offsetX, float offsetY, float blockSize, const std::vector<Color>& colors);
    void drawUI(const Game& game, float offsetX, float offsetY);

    void calculateLayout(int windowW, int windowH, float& blockSize, float& boardOffsetX, float& boardOffsetY);

#ifdef RETRIS_MIYOO_ALLIUM
    void blitToFramebuffer();
#endif
};

} // namespace retris
