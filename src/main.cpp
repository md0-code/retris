#include "Game.hpp"
#include "Menu.hpp"
#include "Renderer.hpp"
#include "InputHandler.hpp"
#include <SDL.h>
#include <iostream>
#include <memory>
#include <chrono>

using namespace retris;

extern "C" int main(int argc, char* argv[]) {
    Renderer renderer;
    if (!renderer.initialize()) {
        std::cerr << "Failed to initialize renderer. Make sure a system font is available." << std::endl;
        return 1;
    }

    Game game;
    Menu menu;
    renderer.setShaderEnabled(menu.getSettings().shaderEnabled);
    InputHandler input;

    auto lastTime = std::chrono::steady_clock::now();
    GameState currentState = GameState::Menu;
    bool running = true;

    // Menu input bindings
    auto menuInput = [&](SDL_Keycode key) {
        menu.handleInput(key);
        if (menu.shouldStartGame()) {
            GameSettings settings = menu.getSettings();
            game.start(settings);
            input.setRepeatDelay(settings.repeatDelay);
            input.setRepeatInterval(settings.repeatInterval);
            input.resetRepeats();
            currentState = game.getState();
            menu.resetStartFlag();
        }
        if (menu.shouldQuit()) {
            running = false;
            menu.resetQuitFlag();
        }
        if (menu.shouldToggleShader()) {
            renderer.setShaderEnabled(menu.getSettings().shaderEnabled);
            menu.resetToggleShaderFlag();
        }
    };

    // Game input bindings
    input.bind(SDLK_LEFT, [&]() {
        if (currentState == GameState::Playing) game.movePiece(-1, 0);
    }, true);
    input.bind(SDLK_RIGHT, [&]() {
        if (currentState == GameState::Playing) game.movePiece(1, 0);
    }, true);
    // Rotation turns once per press; only the moves repeat while held.
    input.bind(SDLK_UP, [&]() {
        if (currentState == GameState::Playing) game.rotatePiece(true);
    });
    input.bind(SDLK_DOWN, [&]() {
        if (currentState == GameState::Playing) game.movePiece(0, 1);
    }, true);
    input.bind(SDLK_SPACE, [&]() {
        if (currentState == GameState::Playing) game.hardDrop();
    });
    input.bind(SDLK_c, [&]() {
        if (currentState == GameState::Playing) game.holdPiece();
    });
    input.bind(SDLK_p, [&]() {
        if (currentState == GameState::Playing) {
            game.pause();
            currentState = GameState::Paused;
            input.resetRepeats();
        } else if (currentState == GameState::Paused) {
            game.resume();
            currentState = GameState::Playing;
        }
    });

    while (running) {
        auto now = std::chrono::steady_clock::now();
        float deltaTime = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        deltaTime = std::min(deltaTime, 0.1f); // cap delta to avoid huge jumps

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_KEYUP) input.handleEvent(event);
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) input.resetRepeats();
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
                if (event.key.keysym.sym == SDLK_F11) {
                    renderer.toggleFullscreen();
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    if (currentState == GameState::Playing) {
                        game.pause();
                        currentState = GameState::Paused;
                        input.resetRepeats();
                    } else if (currentState == GameState::Paused) {
                        currentState = GameState::Menu;
                    } else if (currentState == GameState::GameOver) {
                        currentState = GameState::Menu;
                    } else if (currentState == GameState::Menu) {
                        // Let menu handle escape
                        menuInput(event.key.keysym.sym);
                    }
                } else if (currentState == GameState::Menu || currentState == GameState::GameOver) {
                    if (currentState == GameState::GameOver && event.key.keysym.sym == SDLK_RETURN) {
                        currentState = GameState::Menu;
                    } else if (currentState == GameState::Menu) {
                        menuInput(event.key.keysym.sym);
                    }
                } else if (currentState == GameState::Playing || event.key.keysym.sym == SDLK_p) {
                    input.handleEvent(event);
                    currentState = game.getState();
                }
            }
        }

        if (currentState == GameState::Playing) {
            input.update(deltaTime);
            game.update(deltaTime);
            if (game.getState() == GameState::GameOver) {
                currentState = GameState::GameOver;
            }
        }

        // Render
        switch (currentState) {
            case GameState::Menu:
                menu.update(deltaTime);
                renderer.renderMenu(menu);
                break;
            case GameState::Playing:
                renderer.renderGame(game);
                break;
            case GameState::Paused:
                renderer.renderGame(game);
                renderer.renderPause();
                break;
            case GameState::GameOver:
                renderer.renderGame(game);
                renderer.renderGameOver(game.getScore(), game.getLevel(), game.getLinesCleared());
                break;
        }
        renderer.present();
    }

    renderer.shutdown();
    return 0;
}
