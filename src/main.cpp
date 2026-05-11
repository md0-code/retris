#include "Game.hpp"
#include "Menu.hpp"
#include "Renderer.hpp"
#include "InputHandler.hpp"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <memory>

using namespace retris;

int main() {
    Renderer renderer;
    if (!renderer.initialize()) {
        std::cerr << "Failed to initialize renderer. Make sure a system font is available." << std::endl;
        return 1;
    }

    Game game;
    Menu menu;
    InputHandler input;

    sf::Clock clock;
    GameState currentState = GameState::Menu;
    bool running = true;

    // Menu input bindings
    auto menuInput = [&](sf::Keyboard::Key key) {
        menu.handleInput(key);
        if (menu.shouldStartGame()) {
            GameSettings settings = menu.getSettings();
            game.start(settings);
            input.setRepeatDelay(settings.repeatDelay);
            input.setRepeatInterval(settings.repeatInterval);
            currentState = GameState::Playing;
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
    input.bind(sf::Keyboard::Left, [&]() {
        if (currentState == GameState::Playing) game.movePiece(-1, 0);
    });
    input.bind(sf::Keyboard::Right, [&]() {
        if (currentState == GameState::Playing) game.movePiece(1, 0);
    });
    input.bind(sf::Keyboard::Up, [&]() {
        if (currentState == GameState::Playing) game.rotatePiece(true);
    });
    input.bind(sf::Keyboard::Down, [&]() {
        if (currentState == GameState::Playing) game.movePiece(0, 1);
    });
    input.bind(sf::Keyboard::Space, [&]() {
        if (currentState == GameState::Playing) game.hardDrop();
    });
    input.bind(sf::Keyboard::C, [&]() {
        if (currentState == GameState::Playing) game.holdPiece();
    });
    input.bind(sf::Keyboard::P, [&]() {
        if (currentState == GameState::Playing) {
            game.pause();
            currentState = GameState::Paused;
        } else if (currentState == GameState::Paused) {
            game.resume();
            currentState = GameState::Playing;
        }
    });
    input.bind(sf::Keyboard::F11, [&]() {
        renderer.toggleFullscreen();
    });

    while (running) {
        float deltaTime = clock.restart().asSeconds();
        deltaTime = std::min(deltaTime, 0.1f); // cap delta to avoid huge jumps

        sf::Event event;
        while (renderer.getWindow().pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                running = false;
            }
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape) {
                    if (currentState == GameState::Playing) {
                        game.pause();
                        currentState = GameState::Paused;
                    } else if (currentState == GameState::Paused) {
                        currentState = GameState::Menu;
                    } else if (currentState == GameState::GameOver) {
                        currentState = GameState::Menu;
                    } else if (currentState == GameState::Menu) {
                        // Let menu handle escape
                        menuInput(event.key.code);
                    }
                } else if (currentState == GameState::Menu || currentState == GameState::GameOver) {
                    if (currentState == GameState::GameOver && event.key.code == sf::Keyboard::Enter) {
                        currentState = GameState::Menu;
                    } else {
                        menuInput(event.key.code);
                    }
                } else {
                    input.handleEvent(event);
                }
            }
        }

        if (currentState == GameState::Playing) {
            input.update();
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
