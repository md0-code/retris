#include "Renderer.hpp"
#include "Log.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

#ifdef RETRIS_MIYOO_ALLIUM
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <vector>
#include <cstring>
#endif

namespace retris {

namespace {

SDL_Rect makeRect(float x, float y, float w, float h) {
    return SDL_Rect{
        static_cast<int>(std::round(x)),
        static_cast<int>(std::round(y)),
        std::max(0, static_cast<int>(std::round(w))),
        std::max(0, static_cast<int>(std::round(h)))
    };
}

void setDrawColor(SDL_Renderer* renderer, const Color& color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

} // namespace

Renderer::Renderer()
    : window_(nullptr)
    , renderer_(nullptr)
    , font_(nullptr)
    , fullscreen_(false)
    , windowedWidth_(640)
    , windowedHeight_(480)
    , currentWidth_(640)
    , currentHeight_(480)
    , shaderEnabled_(false)
#ifdef RETRIS_MIYOO_ALLIUM
    , fbDevice_(-1)
#endif
{}

bool Renderer::initialize() {
    logInfo("Renderer::initialize() started");

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "Failed to initialize SDL: " << SDL_GetError() << std::endl;
        logError(std::string("SDL_Init failed: ") + SDL_GetError());
        return false;
    }
    logInfo("SDL_Init succeeded");

    if (TTF_Init() < 0) {
        std::cerr << "Failed to initialize SDL_ttf: " << TTF_GetError() << std::endl;
        logError(std::string("TTF_Init failed: ") + TTF_GetError());
        SDL_Quit();
        return false;
    }
    logInfo("TTF_Init succeeded");

    SDL_DisplayMode displayMode{};
    if (SDL_GetCurrentDisplayMode(0, &displayMode) != 0 || displayMode.w <= 0 || displayMode.h <= 0) {
        displayMode.w = windowedWidth_;
        displayMode.h = windowedHeight_;
        logInfo(std::string("SDL_GetCurrentDisplayMode failed or returned invalid size, using default: ") +
                std::to_string(displayMode.w) + "x" + std::to_string(displayMode.h));
    } else {
        logInfo(std::string("Display mode: ") + std::to_string(displayMode.w) + "x" + std::to_string(displayMode.h));
    }

#ifdef RETRIS_MIYOO_ALLIUM
    logInfo("Miyoo Allium: using native display resolution for offscreen renderer");
#endif

    window_ = SDL_CreateWindow(
        "Retris",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        displayMode.w,
        displayMode.h,
        SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_SHOWN
    );
    if (!window_) {
        std::cerr << "Failed to create window: " << SDL_GetError() << std::endl;
        logError(std::string("SDL_CreateWindow failed: ") + SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        return false;
    }
    logInfo("SDL window created");

    renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        logInfo("Accelerated renderer failed, trying software renderer...");
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer_) {
        std::cerr << "Failed to create SDL renderer: " << SDL_GetError() << std::endl;
        logError(std::string("SDL_CreateRenderer failed: ") + SDL_GetError());
        SDL_DestroyWindow(window_);
        window_ = nullptr;
        TTF_Quit();
        SDL_Quit();
        return false;
    }
    logInfo("SDL renderer created");

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    if (!loadFont()) {
        std::cerr << "Failed to load any system font." << std::endl;
        logError("loadFont failed: no font could be loaded");
        shutdown();
        return false;
    }
    logInfo("Font loaded successfully");

    fullscreen_ = true;
    currentWidth_ = displayMode.w;
    currentHeight_ = displayMode.h;
    shaderEnabled_ = false;

    SDL_ShowWindow(window_);
    SDL_RaiseWindow(window_);

#ifdef RETRIS_MIYOO_ALLIUM
    fbDevice_ = open("/dev/fb0", O_RDWR);
    if (fbDevice_ >= 0) {
        struct fb_var_screeninfo vinfo;
        if (ioctl(fbDevice_, FBIOGET_VSCREENINFO, &vinfo) == 0) {
            logInfo(std::string("Framebuffer opened: ") + std::to_string(vinfo.xres) + "x" +
                    std::to_string(vinfo.yres) + " bpp=" + std::to_string(vinfo.bits_per_pixel));
        } else {
            logError(std::string("FBIOGET_VSCREENINFO failed: ") + strerror(errno));
            close(fbDevice_);
            fbDevice_ = -1;
        }
    } else {
        logError(std::string("Failed to open /dev/fb0: ") + strerror(errno));
    }
#endif

    logInfo("Renderer::initialize() completed successfully");
    return true;
}

bool Renderer::loadFont() {
    std::vector<std::string> fontPaths = {
        "retris.ttf",
        "src/retris.ttf",
        "../../src/retris.ttf",
        "../src/retris.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "C:/Windows/Fonts/tahoma.ttf"
    };

    for (const auto& path : fontPaths) {
        font_ = TTF_OpenFont(path.c_str(), 72);
        if (font_) {
            return true;
        }
    }
    return false;
}

void Renderer::shutdown() {
    if (font_) {
        TTF_CloseFont(font_);
        font_ = nullptr;
    }
    if (renderer_) {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
#ifdef RETRIS_MIYOO_ALLIUM
    if (fbDevice_ >= 0) {
        close(fbDevice_);
        fbDevice_ = -1;
    }
#endif
    TTF_Quit();
    SDL_Quit();
}

void Renderer::toggleFullscreen() {
    fullscreen_ = !fullscreen_;
    if (fullscreen_) {
        SDL_GetWindowSize(window_, &windowedWidth_, &windowedHeight_);
        SDL_SetWindowFullscreen(window_, SDL_WINDOW_FULLSCREEN_DESKTOP);
    } else {
        SDL_SetWindowFullscreen(window_, 0);
        SDL_SetWindowSize(window_, windowedWidth_, windowedHeight_);
        SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
    SDL_GetWindowSize(window_, &currentWidth_, &currentHeight_);
}

void Renderer::setShaderEnabled(bool /*enabled*/) {
    shaderEnabled_ = false;
}

void Renderer::drawText(const std::string& text, float x, float y, int size, const Color& color, bool centerX, bool centerY, bool bold) {
    if (!font_ || !renderer_ || text.empty()) return;

    TTF_SetFontSize(font_, size);
    TTF_SetFontStyle(font_, bold ? TTF_STYLE_BOLD : TTF_STYLE_NORMAL);

    SDL_Color textColor{color.r, color.g, color.b, color.a};
    SDL_Surface* surface = TTF_RenderText_Blended(font_, text.c_str(), textColor);
    if (!surface) return;

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer_, surface);
    if (!texture) {
        SDL_FreeSurface(surface);
        return;
    }

    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(texture, color.a);

    int w = surface->w;
    int h = surface->h;
    SDL_FreeSurface(surface);

    float drawX = centerX ? x - w / 2.0f : x;
    float drawY = centerY ? y - h / 2.0f : y;
    SDL_Rect dest = makeRect(drawX, drawY, static_cast<float>(w), static_cast<float>(h));
    SDL_RenderCopy(renderer_, texture, nullptr, &dest);
    SDL_DestroyTexture(texture);
}

void Renderer::measureText(const std::string& text, int size, bool bold, int& outW, int& outH) {
    if (!font_) { outW = 0; outH = 0; return; }
    TTF_SetFontSize(font_, size);
    TTF_SetFontStyle(font_, bold ? TTF_STYLE_BOLD : TTF_STYLE_NORMAL);
    TTF_SizeText(font_, text.c_str(), &outW, &outH);
}

void Renderer::drawRect(float x, float y, float w, float h, const Color& color, bool fill) {
    if (!renderer_) return;
    setDrawColor(renderer_, color);
    SDL_Rect rect = makeRect(x, y, w, h);
    if (fill) {
        SDL_RenderFillRect(renderer_, &rect);
    } else {
        SDL_RenderDrawRect(renderer_, &rect);
    }
}

void Renderer::drawLine(float x1, float y1, float x2, float y2, const Color& color) {
    if (!renderer_) return;
    setDrawColor(renderer_, color);
    SDL_RenderDrawLine(
        renderer_,
        static_cast<int>(std::round(x1)),
        static_cast<int>(std::round(y1)),
        static_cast<int>(std::round(x2)),
        static_cast<int>(std::round(y2))
    );
}

void Renderer::calculateLayout(int windowW, int windowH, float& blockSize, float& boardOffsetX, float& boardOffsetY) {
    float minMargin = 20.0f;
    float uiWidth = 200.0f;

    float availableWidth = windowW - 2 * minMargin - uiWidth;
    float availableHeight = windowH - 2 * minMargin;

    blockSize = std::min(availableWidth / BOARD_WIDTH, availableHeight / BOARD_HEIGHT);
    blockSize = std::max(6.0f, std::floor(blockSize));

    float boardWidth = blockSize * BOARD_WIDTH;
    float boardHeight = blockSize * BOARD_HEIGHT;

    boardOffsetX = (windowW - boardWidth - uiWidth) / 2 + uiWidth / 2;
    boardOffsetY = (windowH - boardHeight) / 2;
}

void Renderer::drawBlock(float x, float y, float size, const Color& color, bool ghost) {
    if (ghost) {
        drawRect(x, y, size - 1, size - 1, Color(color.r, color.g, color.b, 80));
        drawRect(x, y, size - 1, size - 1, Color(color.r, color.g, color.b, 255), false);
        return;
    }

    drawRect(x, y, size - 1, size - 1, color);
    drawRect(x + 1, y + 1, size - 2, 3, Color(255, 255, 255, 80));
    drawRect(x + 1, y + size - 4, size - 2, 3, Color(0, 0, 0, 80));
}

void Renderer::drawBoard(const Board& board, float offsetX, float offsetY, float blockSize) {
    drawRect(offsetX, offsetY, BOARD_WIDTH * blockSize, BOARD_HEIGHT * blockSize, Color(20, 20, 20));
    drawRect(offsetX, offsetY, BOARD_WIDTH * blockSize, BOARD_HEIGHT * blockSize, Color(100, 100, 100), false);

    Color gridColor(50, 50, 50);
    for (int x = 0; x <= BOARD_WIDTH; ++x) {
        drawLine(offsetX + x * blockSize, offsetY, offsetX + x * blockSize, offsetY + BOARD_HEIGHT * blockSize, gridColor);
    }
    for (int y = 0; y <= BOARD_HEIGHT; ++y) {
        drawLine(offsetX, offsetY + y * blockSize, offsetX + BOARD_WIDTH * blockSize, offsetY + y * blockSize, gridColor);
    }

    for (int y = 0; y < BOARD_HEIGHT; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            Color cell = board.getCell(x, y);
            if (cell != Color::Transparent) {
                drawBlock(offsetX + x * blockSize, offsetY + y * blockSize, blockSize, cell);
            }
        }
    }
}

void Renderer::drawPiece(const Piece& piece, float offsetX, float offsetY, float blockSize, const Color& color, bool ghost) {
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
    Color color = Color::White;
    if (colorIdx >= 0 && colorIdx < static_cast<int>(game.getSettings().blockColors.size())) {
        color = game.getSettings().blockColors[colorIdx];
    }
    drawPiece(ghost, offsetX, offsetY, blockSize, color, true);
}

void Renderer::drawPreview(const std::vector<PieceType>& preview, float offsetX, float offsetY, float blockSize, const std::vector<Color>& colors) {
    float scaleFactor = currentHeight_ / 1080.0f;
    drawText("NEXT", offsetX, offsetY - 45 * scaleFactor, static_cast<int>(36 * scaleFactor), Color::White);

    float yOffset = 0;
    for (size_t i = 0; i < preview.size() && i < PREVIEW_COUNT; ++i) {
        Piece piece(preview[i]);
        const auto& shape = piece.getShape();
        int colorIdx = static_cast<int>(preview[i]);
        Color color = (colorIdx >= 0 && colorIdx < static_cast<int>(colors.size())) ? colors[colorIdx] : Color::White;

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

void Renderer::drawHold(PieceType held, bool hasHeld, float offsetX, float offsetY, float blockSize, const std::vector<Color>& colors) {
    float scaleFactor = currentHeight_ / 1080.0f;
    drawText("HOLD", offsetX, offsetY - 45 * scaleFactor, static_cast<int>(36 * scaleFactor), Color::White);

    if (hasHeld && held != PieceType::None) {
        Piece piece(held);
        const auto& shape = piece.getShape();
        int colorIdx = static_cast<int>(held);
        Color color = (colorIdx >= 0 && colorIdx < static_cast<int>(colors.size())) ? colors[colorIdx] : Color::White;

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
    float scaleFactor = currentHeight_ / 1080.0f;

    drawText("SCORE", offsetX, offsetY, static_cast<int>(30 * scaleFactor), Color::White);
    drawText(std::to_string(game.getScore()), offsetX, offsetY + 38 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White);

    drawText("LEVEL", offsetX, offsetY + 105 * scaleFactor, static_cast<int>(30 * scaleFactor), Color::White);
    drawText(std::to_string(game.getLevel()), offsetX, offsetY + 143 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White);

    drawText("LINES", offsetX, offsetY + 210 * scaleFactor, static_cast<int>(30 * scaleFactor), Color::White);
    drawText(std::to_string(game.getLinesCleared()), offsetX, offsetY + 248 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White);
}

void Renderer::renderMenu(const Menu& menu) {
    SDL_GetWindowSize(window_, &currentWidth_, &currentHeight_);
    setDrawColor(renderer_, Color(26, 26, 38));
    SDL_RenderClear(renderer_);
    menu.render(this);
}

void Renderer::renderGame(const Game& game) {
    SDL_GetWindowSize(window_, &currentWidth_, &currentHeight_);
    setDrawColor(renderer_, Color::Black);
    SDL_RenderClear(renderer_);

    float blockSize, boardOffsetX, boardOffsetY;
    calculateLayout(currentWidth_, currentHeight_, blockSize, boardOffsetX, boardOffsetY);

    drawBoard(game.getBoard(), boardOffsetX, boardOffsetY, blockSize);

    if (game.getState() == GameState::Playing) {
        drawGhostPiece(game, boardOffsetX, boardOffsetY, blockSize);
    }

    int colorIdx = static_cast<int>(game.getCurrentPiece().getType());
    Color pieceColor = Color::White;
    if (colorIdx >= 0 && colorIdx < static_cast<int>(game.getSettings().blockColors.size())) {
        pieceColor = game.getSettings().blockColors[colorIdx];
    }
    drawPiece(game.getCurrentPiece(), boardOffsetX, boardOffsetY, blockSize, pieceColor);

    float previewX = boardOffsetX + BOARD_WIDTH * blockSize + 30;
    float previewY = boardOffsetY + 50;
    drawPreview(game.getPreview(), previewX, previewY, blockSize, game.getSettings().blockColors);

    float holdX = boardOffsetX - 150;
    float holdY = boardOffsetY + 50;
    drawHold(game.getHeldPiece(), game.hasHeldPiece(), holdX, holdY, blockSize, game.getSettings().blockColors);

    drawUI(game, previewX, boardOffsetY + PREVIEW_COUNT * blockSize * 3.5f + 50);
}

void Renderer::renderPause() {
    float scaleFactor = currentHeight_ / 1080.0f;

    drawRect(0, 0, currentWidth_, currentHeight_, Color(0, 0, 0, 180));
    drawText("PAUSED", currentWidth_ / 2.0f, currentHeight_ / 2.0f, static_cast<int>(96 * scaleFactor), Color::Yellow, true, true, true);
    drawText("A / B to resume", currentWidth_ / 2.0f, currentHeight_ / 2.0f + 90 * scaleFactor, static_cast<int>(36 * scaleFactor), Color::White, true, true);
}

void Renderer::renderGameOver(int score, int level, int lines) {
    float scaleFactor = currentHeight_ / 1080.0f;

    drawRect(0, 0, currentWidth_, currentHeight_, Color(0, 0, 0, 200));
    drawText("GAME OVER", currentWidth_ / 2.0f, currentHeight_ / 2.0f - 120 * scaleFactor, static_cast<int>(96 * scaleFactor), Color::Red, true, true, true);
    drawText("Score: " + std::to_string(score), currentWidth_ / 2.0f, currentHeight_ / 2.0f - 15 * scaleFactor, static_cast<int>(48 * scaleFactor), Color::White, true, true);
    drawText("Level: " + std::to_string(level), currentWidth_ / 2.0f, currentHeight_ / 2.0f + 45 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White, true, true);
    drawText("Lines: " + std::to_string(lines), currentWidth_ / 2.0f, currentHeight_ / 2.0f + 98 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White, true, true);
    drawText("Press ENTER for menu", currentWidth_ / 2.0f, currentHeight_ / 2.0f + 180 * scaleFactor, static_cast<int>(36 * scaleFactor), Color::Yellow, true, true);
}

void Renderer::present() {
#ifdef RETRIS_MIYOO_ALLIUM
    blitToFramebuffer();
#endif
    SDL_RenderPresent(renderer_);
}

#ifdef RETRIS_MIYOO_ALLIUM
void Renderer::blitToFramebuffer() {
    if (fbDevice_ < 0 || !renderer_) return;

    struct fb_var_screeninfo vinfo;
    if (ioctl(fbDevice_, FBIOGET_VSCREENINFO, &vinfo) < 0) {
        return;
    }

    // Read pixels in BGRA order (common Linux framebuffer format)
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, currentWidth_, currentHeight_, 32, SDL_PIXELFORMAT_BGRA32);
    if (!surface) {
        logError("Failed to create surface for FB blit");
        return;
    }

    if (SDL_RenderReadPixels(renderer_, nullptr, SDL_PIXELFORMAT_BGRA32, surface->pixels, surface->pitch) != 0) {
        logError(std::string("SDL_RenderReadPixels failed: ") + SDL_GetError());
        SDL_FreeSurface(surface);
        return;
    }

    int fbW = static_cast<int>(vinfo.xres);
    int fbH = static_cast<int>(vinfo.yres);

    // Scale to fit framebuffer while preserving aspect ratio
    float scaleX = static_cast<float>(fbW) / currentWidth_;
    float scaleY = static_cast<float>(fbH) / currentHeight_;
    float scale = std::min(scaleX, scaleY);

    int dstW = static_cast<int>(currentWidth_ * scale);
    int dstH = static_cast<int>(currentHeight_ * scale);
    int offsetX = (fbW - dstW) / 2;
    int offsetY = (fbH - dstH) / 2;

    uint8_t* src = static_cast<uint8_t*>(surface->pixels);

    if (vinfo.bits_per_pixel == 16) {
        std::vector<uint16_t> lineBuf(fbW);
        for (int dstY = 0; dstY < fbH; ++dstY) {
            // Clear line
            std::fill(lineBuf.begin(), lineBuf.end(), 0);

            int srcY = static_cast<int>((fbH - 1 - dstY - offsetY) / scale); // flip Y
            if (srcY >= 0 && srcY < currentHeight_ && dstY >= offsetY && dstY < offsetY + dstH) {
                for (int dstX = 0; dstX < dstW; ++dstX) {
                    int srcX = currentWidth_ - 1 - static_cast<int>(dstX / scale);
                    if (srcX >= 0 && srcX < currentWidth_) {
                        int srcIdx = srcY * surface->pitch + srcX * 4;
                        uint8_t b = src[srcIdx];
                        uint8_t g = src[srcIdx + 1];
                        uint8_t r = src[srcIdx + 2];
                        lineBuf[offsetX + dstX] = static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
                    }
                }
            }
            lseek(fbDevice_, dstY * fbW * 2, SEEK_SET);
            write(fbDevice_, lineBuf.data(), fbW * 2);
        }
    } else if (vinfo.bits_per_pixel == 32) {
        std::vector<uint32_t> lineBuf(fbW);
        for (int dstY = 0; dstY < fbH; ++dstY) {
            std::fill(lineBuf.begin(), lineBuf.end(), 0);

            int srcY = static_cast<int>((fbH - 1 - dstY - offsetY) / scale); // flip Y
            if (srcY >= 0 && srcY < currentHeight_ && dstY >= offsetY && dstY < offsetY + dstH) {
                for (int dstX = 0; dstX < dstW; ++dstX) {
                    int srcX = currentWidth_ - 1 - static_cast<int>(dstX / scale);
                    if (srcX >= 0 && srcX < currentWidth_) {
                        int srcIdx = srcY * surface->pitch + srcX * 4;
                        uint8_t b = src[srcIdx];
                        uint8_t g = src[srcIdx + 1];
                        uint8_t r = src[srcIdx + 2];
                        uint8_t a = src[srcIdx + 3];
                        uint32_t pixel = 0;
                        pixel |= (static_cast<uint32_t>(r) >> (8 - vinfo.red.length)) << vinfo.red.offset;
                        pixel |= (static_cast<uint32_t>(g) >> (8 - vinfo.green.length)) << vinfo.green.offset;
                        pixel |= (static_cast<uint32_t>(b) >> (8 - vinfo.blue.length)) << vinfo.blue.offset;
                        pixel |= (static_cast<uint32_t>(a) >> (8 - vinfo.transp.length)) << vinfo.transp.offset;
                        lineBuf[offsetX + dstX] = pixel;
                    }
                }
            }
            lseek(fbDevice_, dstY * fbW * 4, SEEK_SET);
            write(fbDevice_, lineBuf.data(), fbW * 4);
        }
    }

    SDL_FreeSurface(surface);
}
#endif

} // namespace retris