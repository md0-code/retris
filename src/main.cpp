#include "Game.hpp"
#include "Menu.hpp"
#include "Renderer.hpp"
#include "InputHandler.hpp"
#include "Log.hpp"
#include <SDL.h>
#include <iostream>
#include <memory>
#include <chrono>
#include <string>

#ifdef RETRIS_MIYOO_ALLIUM
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <cstring>
#include <vector>
#endif

using namespace retris;

extern "C" int main(int argc, char* argv[]) {
    bool enableLogging = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--log" || arg == "--debug-log" || arg == "--enable-logging") {
            enableLogging = true;
        }
    }
    Logger::instance().setEnabled(enableLogging);

    logInfo("main() started");

    Renderer renderer;
    logInfo("Initializing renderer...");
    if (!renderer.initialize()) {
        std::cerr << "Failed to initialize renderer. Make sure a system font is available." << std::endl;
        logError("Renderer initialization failed");
        return 1;
    }
    logInfo("Renderer initialized successfully");
    logInfo(std::string("SDL video driver: ") + SDL_GetCurrentVideoDriver());

#ifdef RETRIS_MIYOO_ALLIUM
    struct MiyooInputDevice {
        int fd;
        std::string path;
    };

    std::vector<MiyooInputDevice> miyooInputDevices;
    const char* inputDevicePaths[] = {
        "/dev/input/event0", "/dev/input/event1", "/dev/input/event2", "/dev/input/event3", "/dev/input/event4"
    };
    for (const char* dev : inputDevicePaths) {
        int fd = open(dev, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) {
            logInfo(std::string("Opened input device: ") + dev);
            miyooInputDevices.push_back({fd, dev});
        }
    }
    if (miyooInputDevices.empty()) {
        logError("Failed to open any input device");
    }

    enum class MiyooButton {
        Unknown,
        Up,
        Down,
        Left,
        Right,
        L,
        R,
        L2,
        R2,
        A,
        B,
        X,
        Y,
        Start,
        Select,
        Menu,
        Power
    };

    auto miyooButtonName = [](MiyooButton button) -> const char* {
        switch (button) {
            case MiyooButton::Up: return "Up";
            case MiyooButton::Down: return "Down";
            case MiyooButton::Left: return "Left";
            case MiyooButton::Right: return "Right";
            case MiyooButton::L: return "L";
            case MiyooButton::R: return "R";
            case MiyooButton::L2: return "L2";
            case MiyooButton::R2: return "R2";
            case MiyooButton::A: return "A";
            case MiyooButton::B: return "B";
            case MiyooButton::X: return "X";
            case MiyooButton::Y: return "Y";
            case MiyooButton::Start: return "Start";
            case MiyooButton::Select: return "Select";
            case MiyooButton::Menu: return "Menu";
            case MiyooButton::Power: return "Power";
            default: return "Unknown";
        }
    };

    auto mapLinuxKeyToMiyooButton = [](int code) -> MiyooButton {
        constexpr int MIYOO_KEY_L = 18;
        constexpr int MIYOO_KEY_R = 20;

        switch (code) {
            case KEY_UP:     return MiyooButton::Up;
            case KEY_DOWN:   return MiyooButton::Down;
            case KEY_LEFT:   return MiyooButton::Left;
            case KEY_RIGHT:  return MiyooButton::Right;
            case MIYOO_KEY_L: return MiyooButton::L;
            case MIYOO_KEY_R: return MiyooButton::R;

#ifdef BTN_DPAD_UP
            case BTN_DPAD_UP:    return MiyooButton::Up;
#endif
#ifdef BTN_DPAD_DOWN
            case BTN_DPAD_DOWN:  return MiyooButton::Down;
#endif
#ifdef BTN_DPAD_LEFT
            case BTN_DPAD_LEFT:  return MiyooButton::Left;
#endif
#ifdef BTN_DPAD_RIGHT
            case BTN_DPAD_RIGHT: return MiyooButton::Right;
#endif

#ifdef BTN_SOUTH
            case BTN_SOUTH:  return MiyooButton::A;
#endif
#ifdef BTN_EAST
            case BTN_EAST:   return MiyooButton::B;
#endif
#ifdef BTN_NORTH
            case BTN_NORTH:  return MiyooButton::X;
#endif
#ifdef BTN_WEST
            case BTN_WEST:   return MiyooButton::Y;
#endif
#ifdef BTN_START
            case BTN_START:  return MiyooButton::Start;
#endif
#ifdef BTN_SELECT
            case BTN_SELECT: return MiyooButton::Select;
#endif

            case KEY_SPACE:      return MiyooButton::A;
            case KEY_LEFTCTRL:   return MiyooButton::B;
            case KEY_LEFTSHIFT:  return MiyooButton::X;
            case KEY_LEFTALT:    return MiyooButton::Y;
            case KEY_ENTER:      return MiyooButton::Start;
            case KEY_TAB:        return MiyooButton::L2;
            case KEY_BACKSPACE:  return MiyooButton::R2;
            case KEY_RIGHTCTRL:  return MiyooButton::Select;
            case KEY_RIGHTSHIFT: return MiyooButton::Select;
            case KEY_ESC:        return MiyooButton::Menu;
            case KEY_HOME:       return MiyooButton::Menu;
            case KEY_POWER:      return MiyooButton::Power;
            default:             return MiyooButton::Unknown;
        }
    };
#endif

    Game game;
    Menu menu;
    renderer.setShaderEnabled(menu.getSettings().shaderEnabled);
    InputHandler input;

    auto lastTime = std::chrono::steady_clock::now();
    GameState currentState = GameState::Menu;
    bool inGameOptions = false;
    bool resumeAfterOptions = false;
    bool running = true;

#ifdef RETRIS_MIYOO_ALLIUM
    auto mapMiyooButtonToSDL = [&](MiyooButton button) -> SDL_Keycode {
        bool inGameplay = currentState == GameState::Playing;
        switch (button) {
            case MiyooButton::Up: return SDLK_UP;
            case MiyooButton::Down: return SDLK_DOWN;
            case MiyooButton::Left: return SDLK_LEFT;
            case MiyooButton::Right: return SDLK_RIGHT;
            case MiyooButton::L:
            case MiyooButton::R:
            case MiyooButton::L2:
            case MiyooButton::R2:
            case MiyooButton::Power:
                return SDLK_UNKNOWN;
            case MiyooButton::A: return inGameplay ? SDLK_UP : SDLK_RETURN;
            case MiyooButton::B: return inGameplay ? SDLK_SPACE : SDLK_b;
            case MiyooButton::X: return inGameplay ? SDLK_c : SDLK_UNKNOWN;
            case MiyooButton::Y: return inGameplay ? SDLK_DOWN : SDLK_UNKNOWN;
            case MiyooButton::Start: return SDLK_RETURN;
            case MiyooButton::Select: return SDLK_TAB;
            case MiyooButton::Menu: return SDLK_ESCAPE;
            default: return SDLK_UNKNOWN;
        }
    };

    auto pollMiyooInput = [&]() {
        struct input_event ev;
        for (const auto& device : miyooInputDevices) {
            while (read(device.fd, &ev, sizeof(ev)) == sizeof(ev)) {
                if (ev.type == EV_KEY && ev.value != 2) {
                    MiyooButton button = mapLinuxKeyToMiyooButton(ev.code);
                    SDL_Keycode key = mapMiyooButtonToSDL(button);
                    std::string line = device.path + " code=" + std::to_string(ev.code) +
                                       " value=" + std::to_string(ev.value) +
                                       " button=" + miyooButtonName(button) +
                                       " mapped=" + SDL_GetKeyName(key);
                    logInfo(std::string("Raw input ") + line);
                    if (key != SDLK_UNKNOWN) {
                        SDL_Event sdlEv;
                        std::memset(&sdlEv, 0, sizeof(sdlEv));
                        sdlEv.type = (ev.value > 0) ? SDL_KEYDOWN : SDL_KEYUP;
                        sdlEv.key.keysym.sym = key;
                        sdlEv.key.repeat = 0;
                        SDL_PushEvent(&sdlEv);
                    }
                }
            }
        }
    };
#endif

    auto applyLiveOptions = [&]() {
        GameSettings settings = menu.getSettings();
        input.setRepeatDelay(settings.repeatDelay);
        input.setRepeatInterval(settings.repeatInterval);
        renderer.setShaderEnabled(settings.shaderEnabled);
        if (inGameOptions) {
            game.applySettings(settings);
        }
    };

    // Menu input bindings
    auto menuInput = [&](SDL_Keycode key) {
        menu.handleInput(key);
        applyLiveOptions();
        if (inGameOptions && menu.getState() == MenuState::Main) {
            inGameOptions = false;
            if (resumeAfterOptions) {
                game.resume();
                currentState = GameState::Playing;
            } else {
                currentState = GameState::Paused;
            }
            return;
        }
        if (menu.shouldStartGame()) {
            GameSettings settings = menu.getSettings();
            game.start(settings);
            input.resetRepeats();
            input.setRepeatDelay(settings.repeatDelay);
            input.setRepeatInterval(settings.repeatInterval);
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
    input.bind(SDLK_UP, [&]() {
        if (currentState == GameState::Playing) game.rotatePiece(true);
    }, true);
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
            input.resetRepeats();
            currentState = GameState::Paused;
        } else if (currentState == GameState::Paused) {
            game.resume();
            currentState = GameState::Playing;
        }
    });

    int frameCount = 0;
    while (running) {
        auto now = std::chrono::steady_clock::now();
        float deltaTime = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        deltaTime = std::min(deltaTime, 0.1f); // cap delta to avoid huge jumps

        if (++frameCount <= 5 || frameCount % 60 == 0) {
            logInfo("Frame " + std::to_string(frameCount) + " state=" + std::to_string(static_cast<int>(currentState)));
        }

#ifdef RETRIS_MIYOO_ALLIUM
        pollMiyooInput();
#endif

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_KEYUP) input.handleEvent(event);
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                input.resetRepeats();
            }
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
                if (event.key.keysym.sym == SDLK_F11) {
                    renderer.toggleFullscreen();
                } else if (event.key.keysym.sym == SDLK_TAB && currentState != GameState::GameOver) {
                    if (currentState == GameState::Playing) {
                        game.pause();
                        input.resetRepeats();
                        resumeAfterOptions = true;
                        inGameOptions = true;
                        currentState = GameState::Menu;
                    } else if (currentState == GameState::Paused) {
                        resumeAfterOptions = false;
                        inGameOptions = true;
                        currentState = GameState::Menu;
                    } else {
                        menu.showOptions();
                        continue;
                    }
                    menu.showOptions();
#ifdef RETRIS_MIYOO_ALLIUM
                } else if (currentState == GameState::Paused &&
                  (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_b)) {
                    game.resume();
                    currentState = GameState::Playing;
#endif
                } else if (event.key.keysym.sym == SDLK_ESCAPE) {
                    if (currentState == GameState::Playing) {
                        game.pause();
                        input.resetRepeats();
                        currentState = GameState::Paused;
                    } else if (currentState == GameState::Paused) {
                        currentState = GameState::Menu;
                    } else if (currentState == GameState::GameOver) {
                        running = false;
                    } else if (currentState == GameState::Menu) {
                        // Let menu handle escape
                        menuInput(event.key.keysym.sym);
                    }
                } else if (currentState == GameState::Menu || currentState == GameState::GameOver) {
                    if (currentState == GameState::GameOver) {
                        if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_b) {
                            currentState = GameState::Menu;
                        }
                        // Ignore all other keys on game over screen
                    } else {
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

    logInfo("Main loop exited, shutting down renderer");
    renderer.shutdown();

#ifdef RETRIS_MIYOO_ALLIUM
    for (const auto& device : miyooInputDevices) {
        close(device.fd);
    }
#endif

    return 0;
}
