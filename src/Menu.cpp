#include "Menu.hpp"
#include <cmath>

namespace retris {

Menu::Menu()
    : state_(MenuState::Main)
    , selectedIndex_(0)
    , startGame_(false)
    , quitRequested_(false)
    , toggleShader_(false)
    , colorPresetIndex_(0)
    , blinkTimer_(0)
    , showCursor_(true)
{
    settings_.blockColors = getDefaultColors();
    buildMainMenu();
}

void Menu::setState(MenuState state) {
    state_ = state;
    selectedIndex_ = 0;
    switch (state) {
        case MenuState::Main: buildMainMenu(); break;
        case MenuState::Settings: buildSettingsMenu(); break;
        case MenuState::Colors: buildColorsMenu(); break;
    }
}

void Menu::buildMainMenu() {
    items_.clear();
    items_.push_back({"PLAY", [this]() { startGame_ = true; }, true, sf::Color::Green});
    items_.push_back({"SETTINGS", [this]() { setState(MenuState::Settings); }, true, sf::Color::White});
    items_.push_back({"QUIT", [this]() { quitRequested_ = true; }, true, sf::Color::White});
}

void Menu::buildSettingsMenu() {
    items_.clear();

    auto fmtDelay = [this]() -> std::string {
        char buf[16];
        snprintf(buf, sizeof(buf), "%.2f", settings_.repeatDelay);
        return buf;
    };
    auto fmtInterval = [this]() -> std::string {
        char buf[16];
        snprintf(buf, sizeof(buf), "%.2f", settings_.repeatInterval);
        return buf;
    };

    items_.push_back({"START LEVEL", nullptr, true, sf::Color::White,
        [this]() {
            settings_.startLevel = ((settings_.startLevel - 2 + 10) % 10) + 1;
            buildSettingsMenu();
        },
        [this]() {
            settings_.startLevel = settings_.startLevel % 10 + 1;
            buildSettingsMenu();
        },
        std::to_string(settings_.startLevel)
    });
    items_.push_back({"TRASH LINES", nullptr, true, sf::Color::White,
        [this]() {
            settings_.trashLines = (settings_.trashLines + 10) % 11;
            buildSettingsMenu();
        },
        [this]() {
            settings_.trashLines = (settings_.trashLines + 1) % 11;
            buildSettingsMenu();
        },
        std::to_string(settings_.trashLines)
    });
    items_.push_back({"REPEAT DELAY", nullptr, true, sf::Color::White,
        [this]() {
            settings_.repeatDelay = std::max(0.05f, settings_.repeatDelay - 0.05f);
            buildSettingsMenu();
        },
        [this]() {
            settings_.repeatDelay = std::min(0.40f, settings_.repeatDelay + 0.05f);
            buildSettingsMenu();
        },
        fmtDelay() + "s"
    });
    items_.push_back({"REPEAT INTERVAL", nullptr, true, sf::Color::White,
        [this]() {
            settings_.repeatInterval = std::max(0.01f, settings_.repeatInterval - 0.01f);
            buildSettingsMenu();
        },
        [this]() {
            settings_.repeatInterval = std::min(0.10f, settings_.repeatInterval + 0.01f);
            buildSettingsMenu();
        },
        fmtInterval() + "s"
    });
    items_.push_back({"BLOCK COLORS", [this]() { setState(MenuState::Colors); }, true, sf::Color::White, nullptr, nullptr, getColorPresets()[colorPresetIndex_].name});
    items_.push_back({"RETRO CRT EFFECT", nullptr, true, sf::Color::White,
        [this]() {
            settings_.shaderEnabled = !settings_.shaderEnabled;
            toggleShader_ = true;
            buildSettingsMenu();
        },
        [this]() {
            settings_.shaderEnabled = !settings_.shaderEnabled;
            toggleShader_ = true;
            buildSettingsMenu();
        },
        settings_.shaderEnabled ? "ON" : "OFF"
    });
    items_.push_back({"RETURN TO MAIN MENU", [this]() { setState(MenuState::Main); }, true, sf::Color::Green});
}

void Menu::buildColorsMenu() {
    items_.clear();

    items_.push_back({"PRESET: " + getColorPresets()[colorPresetIndex_].name,
        nullptr, true, sf::Color::White,
        [this]() {
            auto presets = getColorPresets();
            colorPresetIndex_ = (colorPresetIndex_ - 1 + static_cast<int>(presets.size())) % static_cast<int>(presets.size());
            settings_.blockColors = presets[colorPresetIndex_].colors;
            buildColorsMenu();
        },
        [this]() {
            auto presets = getColorPresets();
            colorPresetIndex_ = (colorPresetIndex_ + 1) % static_cast<int>(presets.size());
            settings_.blockColors = presets[colorPresetIndex_].colors;
            buildColorsMenu();
        }
    });

    const char* names[] = {"I", "O", "T", "S", "Z", "J", "L"};
    for (int i = 0; i < 7; ++i) {
        items_.push_back({names[i], nullptr, false, settings_.blockColors[i]});
    }

    items_.push_back({"BACK", [this]() { setState(MenuState::Settings); }, true, sf::Color::White});
}

void Menu::handleInput(sf::Keyboard::Key key) {
    // Handle left/right arrows for adjustable items
    if (key == sf::Keyboard::Left || key == sf::Keyboard::Right) {
        if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(items_.size())) {
            if (key == sf::Keyboard::Left && items_[selectedIndex_].onLeft) {
                items_[selectedIndex_].onLeft();
                return;
            }
            if (key == sf::Keyboard::Right && items_[selectedIndex_].onRight) {
                items_[selectedIndex_].onRight();
                return;
            }
        }
    }

    switch (key) {
        case sf::Keyboard::Up:
            do {
                selectedIndex_ = (selectedIndex_ - 1 + static_cast<int>(items_.size())) % items_.size();
            } while (!items_[selectedIndex_].selectable);
            break;
        case sf::Keyboard::Down:
            do {
                selectedIndex_ = (selectedIndex_ + 1) % items_.size();
            } while (!items_[selectedIndex_].selectable);
            break;
        case sf::Keyboard::Enter:
            if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(items_.size())) {
                if (items_[selectedIndex_].action) {
                    items_[selectedIndex_].action();
                }
            }
            break;
        case sf::Keyboard::Escape:
            if (state_ == MenuState::Settings) setState(MenuState::Main);
            else if (state_ == MenuState::Colors) setState(MenuState::Settings);
            else if (state_ == MenuState::Main) quitRequested_ = true;
            break;
        default:
            break;
    }
}

void Menu::update(float /*deltaTime*/) {
    // blinking removed to prevent menu flicker
}

void Menu::render(sf::RenderTarget& target, const sf::Font& font) const {
    sf::Vector2u size = target.getSize();
    float centerX = size.x / 2.0f;
    float startY = size.y / 4.0f;
    float scaleFactor = size.y / 1080.0f;
    float spacing = 80.0f * scaleFactor;
    int baseFontSize = static_cast<int>(56 * scaleFactor);

    // Title - multi-color text on all menus
    float menuStartY = startY;
    {
        const char* titleChars = "RETRIS";
        const sf::Color titleColors[] = {
            sf::Color(255, 0, 0),     // R - Red
            sf::Color(255, 165, 0),   // E - Orange
            sf::Color(255, 255, 0),   // T - Yellow
            sf::Color(0, 255, 0),     // R - Green
            sf::Color(0, 255, 255),   // I - Cyan
            sf::Color(148, 0, 211)    // S - Purple
        };
        int titleSize = static_cast<int>(144 * scaleFactor);
        float letterSpacing = 20.0f * scaleFactor;
        float totalWidth = 0.0f;
        std::vector<float> charWidths;
        for (int i = 0; i < 6; ++i) {
            sf::Text t;
            t.setFont(font);
            t.setString(titleChars[i]);
            t.setCharacterSize(titleSize);
            t.setStyle(sf::Text::Bold);
            sf::FloatRect b = t.getLocalBounds();
            charWidths.push_back(b.width);
            totalWidth += b.width;
        }
        totalWidth += letterSpacing * 5;
        float x = centerX - totalWidth / 2.0f;
        float y = startY - 60 * scaleFactor;
        for (int i = 0; i < 6; ++i) {
            sf::Text t;
            t.setFont(font);
            t.setString(titleChars[i]);
            t.setCharacterSize(titleSize);
            t.setFillColor(titleColors[i]);
            t.setStyle(sf::Text::Bold);
            sf::FloatRect b = t.getLocalBounds();
            t.setOrigin(b.left, b.top + b.height / 2);
            t.setPosition(x, y);
            target.draw(t);
            x += charWidths[i] + letterSpacing;
        }
        menuStartY = startY + 100 * scaleFactor;
    }

    for (size_t i = 0; i < items_.size(); ++i) {
        bool isSelected = static_cast<int>(i) == selectedIndex_;
        float itemY = menuStartY + i * spacing;

        if (state_ == MenuState::Settings && !items_[i].value.empty()) {
            // Settings menu: label left-aligned, value right-aligned
            float labelX = centerX - 450.0f * scaleFactor;
            float valueX = centerX + 450.0f * scaleFactor;

            sf::Text label;
            label.setFont(font);
            label.setString(items_[i].text);
            label.setCharacterSize(baseFontSize);
            label.setFillColor(isSelected ? sf::Color::Yellow : items_[i].color);
            label.setStyle(isSelected ? sf::Text::Bold : sf::Text::Regular);
            if (isSelected && showCursor_) {
                label.setString("> " + items_[i].text);
            }
            sf::FloatRect lb = label.getLocalBounds();
            label.setOrigin(lb.left, lb.top + lb.height / 2);
            label.setPosition(labelX, itemY);
            target.draw(label);

            sf::Text value;
            value.setFont(font);
            value.setString(items_[i].value);
            value.setCharacterSize(baseFontSize);
            value.setFillColor(isSelected ? sf::Color::Yellow : items_[i].color);
            value.setStyle(isSelected ? sf::Text::Bold : sf::Text::Regular);
            if (isSelected && showCursor_) {
                value.setString(items_[i].value + " <");
            }
            sf::FloatRect vb = value.getLocalBounds();
            value.setOrigin(vb.left + vb.width, vb.top + vb.height / 2);
            value.setPosition(valueX, itemY);
            target.draw(value);
        } else {
            // Other menus: centered single text
            sf::Text text;
            text.setFont(font);
            text.setString(items_[i].text);
            text.setCharacterSize(baseFontSize);

            if (isSelected) {
                text.setFillColor(sf::Color::Yellow);
                text.setStyle(sf::Text::Bold);
                if (showCursor_) {
                    text.setString("> " + items_[i].text + " <");
                }
            } else {
                text.setFillColor(items_[i].color);
                text.setStyle(sf::Text::Regular);
            }

            sf::FloatRect bounds = text.getLocalBounds();
            text.setOrigin(bounds.left + bounds.width / 2, bounds.top + bounds.height / 2);
            text.setPosition(centerX, itemY);
            target.draw(text);
        }
    }

    if (state_ == MenuState::Colors) {
        // Draw color preview blocks next to each piece name
        const char* pieceNames[] = {"I", "O", "T", "S", "Z", "J", "L"};
        float previewX = centerX + 120.0f * scaleFactor;
        float blockSize = 30.0f * scaleFactor;
        for (int i = 0; i < 7; ++i) {
            sf::RectangleShape block(sf::Vector2f(blockSize, blockSize));
            block.setFillColor(settings_.blockColors[i]);
            // piece name items start at index 1 (after PRESET row)
            float blockY = menuStartY + (i + 1) * spacing - blockSize / 2.0f;
            block.setPosition(previewX, blockY);
            target.draw(block);
        }

        sf::Text hint;
        hint.setFont(font);
        hint.setString("LEFT/RIGHT: Change Preset");
        hint.setCharacterSize(static_cast<int>(36 * scaleFactor));
        hint.setFillColor(sf::Color(200, 200, 200));
        sf::FloatRect hb = hint.getLocalBounds();
        hint.setOrigin(hb.width / 2, hb.height / 2);
        hint.setPosition(centerX, size.y - 40.0f * scaleFactor);
        target.draw(hint);
    }
}

} // namespace retris
