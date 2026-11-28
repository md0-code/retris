#include "Menu.hpp"
#include "Renderer.hpp"
#include <cmath>
#include <fstream>
#include <sstream>
#include <locale>
#include <iostream>
#include <algorithm>
#include <cctype>

namespace retris {

namespace {
    std::string trim(const std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    std::string toLower(const std::string& s) {
        std::string result = s;
        std::transform(result.begin(), result.end(), result.begin(),
            [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
        return result;
    }

    template<typename T>
    bool readSetting(const std::string& text, T minimum, T maximum, T& destination) {
        std::istringstream input(text);
        input.imbue(std::locale::classic());
        T value;
        if (!(input >> value) || !input.eof() || !(value >= minimum && value <= maximum)) return false;
        destination = value;
        return true;
    }
}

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
    loadConfig();
#ifdef RETRIS_MIYOO_ALLIUM
    settings_.shaderEnabled = false;
#endif
    buildMainMenu();
}

Menu::~Menu() {
    saveConfig();
}

void Menu::loadConfig() {
    std::ifstream file("retris.yaml");
    if (!file) return;

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line.substr(0, line.find('#')));
        if (line.empty() || line[0] == '#') continue;

        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;

        std::string key = trim(line.substr(0, colon));
        std::string value = trim(line.substr(colon + 1));

        if (key == "start_level") {
            readSetting(value, 1, 10, settings_.startLevel);
        } else if (key == "trash_lines") {
            readSetting(value, 0, 10, settings_.trashLines);
        } else if (key == "repeat_delay") {
            readSetting(value, 0.05f, 0.40f, settings_.repeatDelay);
        } else if (key == "repeat_interval") {
            readSetting(value, 0.01f, 0.10f, settings_.repeatInterval);
        } else if (key == "shader_enabled") {
#ifndef RETRIS_MIYOO_ALLIUM
            value = toLower(value);
            if (value == "true" || value == "1") settings_.shaderEnabled = true;
            if (value == "false" || value == "0") settings_.shaderEnabled = false;
#endif
        } else if (key == "color_preset") {
            auto presets = getColorPresets();
            if (readSetting(value, 0, static_cast<int>(presets.size()) - 1, colorPresetIndex_)) {
                settings_.blockColors = presets[colorPresetIndex_].colors;
            }
        }
    }
}

void Menu::saveConfig() const {
    std::ofstream file("retris.yaml");
    if (!file) return;

    file << "# Retris configuration\n";
    file << "start_level: " << settings_.startLevel << "\n";
    file << "trash_lines: " << settings_.trashLines << "\n";
    file << "repeat_delay: " << settings_.repeatDelay << "\n";
    file << "repeat_interval: " << settings_.repeatInterval << "\n";
    file << "shader_enabled: " << (settings_.shaderEnabled ? "true" : "false") << "\n";
    file << "color_preset: " << colorPresetIndex_ << "\n";
}

void Menu::setState(MenuState state) {
    state_ = state;
    selectedIndex_ = 0;
    switch (state) {
        case MenuState::Main: buildMainMenu(); break;
        case MenuState::Settings: buildSettingsMenu(); break;
    }
}

void Menu::showOptions() {
    setState(MenuState::Settings);
}

std::string Menu::getPresetShortName(int index) const {
    auto presets = getColorPresets();
    if (index < 0 || index >= static_cast<int>(presets.size())) return "CLASSIC";
    const std::string& name = presets[index].name;
    if (name == "MONOCHROME") return "MONO";
    if (name == "PHOSPHOR GREEN") return "GREEN";
    return name;
}

void Menu::buildMainMenu() {
    items_.clear();
    items_.push_back({"PLAY", [this]() { startGame_ = true; }, true, Color::Green});
    items_.push_back({"SETTINGS", [this]() { setState(MenuState::Settings); }, true, Color::White});
    items_.push_back({"QUIT", [this]() { quitRequested_ = true; }, true, Color::White});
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

    items_.push_back({"START LEVEL", nullptr, true, Color::White,
        [this]() {
            settings_.startLevel = ((settings_.startLevel - 2 + 10) % 10) + 1;
            saveConfig();
            buildSettingsMenu();
        },
        [this]() {
            settings_.startLevel = settings_.startLevel % 10 + 1;
            saveConfig();
            buildSettingsMenu();
        },
        std::to_string(settings_.startLevel)
    });
    items_.push_back({"TRASH LINES", nullptr, true, Color::White,
        [this]() {
            settings_.trashLines = (settings_.trashLines + 10) % 11;
            saveConfig();
            buildSettingsMenu();
        },
        [this]() {
            settings_.trashLines = (settings_.trashLines + 1) % 11;
            saveConfig();
            buildSettingsMenu();
        },
        std::to_string(settings_.trashLines)
    });
    items_.push_back({"REPEAT DELAY", nullptr, true, Color::White,
        [this]() {
            settings_.repeatDelay = std::max(0.05f, settings_.repeatDelay - 0.05f);
            saveConfig();
            buildSettingsMenu();
        },
        [this]() {
            settings_.repeatDelay = std::min(0.40f, settings_.repeatDelay + 0.05f);
            saveConfig();
            buildSettingsMenu();
        },
        fmtDelay() + "s"
    });
    items_.push_back({"REPEAT INTERVAL", nullptr, true, Color::White,
        [this]() {
            settings_.repeatInterval = std::max(0.01f, settings_.repeatInterval - 0.01f);
            saveConfig();
            buildSettingsMenu();
        },
        [this]() {
            settings_.repeatInterval = std::min(0.10f, settings_.repeatInterval + 0.01f);
            saveConfig();
            buildSettingsMenu();
        },
        fmtInterval() + "s"
    });
    items_.push_back({"PALETTE", nullptr, true, Color::White,
        [this]() {
            auto presets = getColorPresets();
            colorPresetIndex_ = (colorPresetIndex_ - 1 + static_cast<int>(presets.size())) % static_cast<int>(presets.size());
            settings_.blockColors = presets[colorPresetIndex_].colors;
            saveConfig();
            buildSettingsMenu();
        },
        [this]() {
            auto presets = getColorPresets();
            colorPresetIndex_ = (colorPresetIndex_ + 1) % static_cast<int>(presets.size());
            settings_.blockColors = presets[colorPresetIndex_].colors;
            saveConfig();
            buildSettingsMenu();
        },
        getPresetShortName(colorPresetIndex_)
    });
#ifndef RETRIS_MIYOO_ALLIUM
    items_.push_back({"RETRO CRT EFFECT", nullptr, true, Color::White,
        [this]() {
            settings_.shaderEnabled = !settings_.shaderEnabled;
            toggleShader_ = true;
            saveConfig();
            buildSettingsMenu();
        },
        [this]() {
            settings_.shaderEnabled = !settings_.shaderEnabled;
            toggleShader_ = true;
            saveConfig();
            buildSettingsMenu();
        },
        settings_.shaderEnabled ? "ON" : "OFF"
    });
#endif
    items_.push_back({"RETURN", [this]() { setState(MenuState::Main); }, true, Color::Green});
}

void Menu::handleInput(SDL_Keycode key) {
    // Handle left/right arrows for adjustable items
    if (key == SDLK_LEFT || key == SDLK_RIGHT) {
        if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(items_.size())) {
            const auto action = key == SDLK_LEFT ? items_[selectedIndex_].onLeft : items_[selectedIndex_].onRight;
            if (action) {
                action();
                return;
            }
        }
    }

    switch (key) {
        case SDLK_TAB:
            showOptions();
            break;
        case SDLK_UP:
            do {
                selectedIndex_ = (selectedIndex_ - 1 + static_cast<int>(items_.size())) % items_.size();
            } while (!items_[selectedIndex_].selectable);
            break;
        case SDLK_DOWN:
            do {
                selectedIndex_ = (selectedIndex_ + 1) % items_.size();
            } while (!items_[selectedIndex_].selectable);
            break;
        case SDLK_RETURN:
        case SDLK_SPACE:
            if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(items_.size())) {
                const auto action = items_[selectedIndex_].action;
                if (action) {
                    action();
                }
            }
            break;
        case SDLK_ESCAPE:
            if (state_ == MenuState::Settings) setState(MenuState::Main);
            else if (state_ == MenuState::Main) quitRequested_ = true;
            break;
        case SDLK_b:
            if (state_ == MenuState::Settings) setState(MenuState::Main);
            // B does nothing on main menu (does not quit)
            break;
        default:
            break;
    }
}

void Menu::update(float /*deltaTime*/) {
    // blinking removed to prevent menu flicker
}

void Menu::render(Renderer* renderer) const {
    int windowW = 0, windowH = 0;
    SDL_GetWindowSize(renderer->getWindow(), &windowW, &windowH);

    float centerX = windowW / 2.0f;
    float startY = windowH / 4.0f;
    float scaleFactor = windowH / 1080.0f;
    float spacing = 80.0f * scaleFactor;
    int baseFontSize = static_cast<int>(56 * scaleFactor);

    // Title - multi-color text on all menus
    float menuStartY = startY;
    {
        const char* titleChars = "RETRIS";
        const Color titleColors[] = {
            Color(255, 0, 0),     // R - Red
            Color(255, 165, 0),   // E - Orange
            Color(255, 255, 0),   // T - Yellow
            Color(0, 255, 0),     // R - Green
            Color(0, 255, 255),   // I - Cyan
            Color(148, 0, 211)    // S - Purple
        };
        int titleSize = static_cast<int>(144 * scaleFactor);
        float letterSpacing = 20.0f * scaleFactor;
        float totalWidth = 0.0f;
        std::vector<float> charWidths;
        for (int i = 0; i < 6; ++i) {
            int w = 0, h = 0;
            renderer->measureText(std::string(1, titleChars[i]), titleSize, true, w, h);
            charWidths.push_back(static_cast<float>(w));
            totalWidth += static_cast<float>(w);
        }
        totalWidth += letterSpacing * 5;
        float x = centerX - totalWidth / 2.0f;
        float y = startY - 60 * scaleFactor;
        for (int i = 0; i < 6; ++i) {
            renderer->drawText(std::string(1, titleChars[i]), x, y, titleSize, titleColors[i], false, true, true);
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

            std::string labelText = isSelected && showCursor_ ? "> " + items_[i].text : items_[i].text;
            Color labelColor = isSelected ? Color::Yellow : items_[i].color;
            renderer->drawText(labelText, labelX, itemY, baseFontSize, labelColor, false, true, isSelected);

            std::string valueText = isSelected && showCursor_ ? items_[i].value + " <" : items_[i].value;
            Color valueColor = isSelected ? Color::Yellow : items_[i].color;
            // Measure value text to right-align
            int vw = 0, vh = 0;
            renderer->measureText(valueText, baseFontSize, isSelected, vw, vh);
            renderer->drawText(valueText, valueX - vw, itemY, baseFontSize, valueColor, false, true, isSelected);
        } else {
            // Other menus: centered single text
            std::string text = items_[i].text;
            Color textColor = items_[i].color;
            bool bold = false;
            if (isSelected) {
                textColor = Color::Yellow;
                bold = true;
                if (showCursor_) {
                    text = "> " + items_[i].text + " <";
                }
            }
            renderer->drawText(text, centerX, itemY, baseFontSize, textColor, true, true, bold);
        }
    }

}

} // namespace retris
