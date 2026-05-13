#pragma once
#include "Utils.hpp"
#include <SDL.h>
#include <functional>
#include <vector>
#include <string>

namespace retris {

class Renderer; // forward declaration

enum class MenuState {
    Main,
    Settings
};

struct MenuItem {
    std::string text;
    std::function<void()> action;
    bool selectable;
    Color color;
    std::function<void()> onLeft;
    std::function<void()> onRight;
    std::string value; // right-aligned value for settings menus
};

class Menu {
public:
    Menu();
    ~Menu();

    void handleInput(SDL_Keycode key);
    void update(float deltaTime);
    void render(Renderer* renderer) const;
    void showOptions();
    MenuState getState() const { return state_; }

    bool shouldStartGame() const { return startGame_; }
    bool shouldQuit() const { return quitRequested_; }
    GameSettings getSettings() const { return settings_; }
    void resetStartFlag() { startGame_ = false; }
    void resetQuitFlag() { quitRequested_ = false; }
    bool shouldToggleShader() const { return toggleShader_; }
    void resetToggleShaderFlag() { toggleShader_ = false; }

private:
    MenuState state_;
    std::vector<MenuItem> items_;
    int selectedIndex_;
    GameSettings settings_;
    bool startGame_;
    bool quitRequested_;
    bool toggleShader_;
    int colorPresetIndex_;
    float blinkTimer_;
    bool showCursor_;

    void buildMainMenu();
    void buildSettingsMenu();
    void setState(MenuState state);
    std::string getPresetShortName(int index) const;

    void loadConfig();
    void saveConfig() const;
};

} // namespace retris
