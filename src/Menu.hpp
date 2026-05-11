#pragma once
#include "Utils.hpp"
#include <SFML/Graphics.hpp>
#include <functional>
#include <vector>
#include <string>

namespace retris {

enum class MenuState {
    Main,
    Settings,
    Colors
};

struct MenuItem {
    std::string text;
    std::function<void()> action;
    bool selectable;
    sf::Color color;
    std::function<void()> onLeft;
    std::function<void()> onRight;
    std::string value; // right-aligned value for settings menus
};

class Menu {
public:
    Menu();

    void handleInput(sf::Keyboard::Key key);
    void update(float deltaTime);
    void render(sf::RenderTarget& target, const sf::Font& font) const;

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
    void buildColorsMenu();
    void setState(MenuState state);
};

} // namespace retris
