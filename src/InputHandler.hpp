#pragma once
#include <SFML/Window.hpp>
#include <functional>
#include <map>

namespace retris {

class InputHandler {
public:
    using Action = std::function<void()>;

    void bind(sf::Keyboard::Key key, Action action);
    void handleEvent(const sf::Event& event);
    void update(); // for continuous key presses (soft drop)

    void setRepeatDelay(float delay) { repeatDelay_ = delay; }
    void setRepeatInterval(float interval) { repeatInterval_ = interval; }

private:
    std::map<sf::Keyboard::Key, Action> bindings_;
    std::map<sf::Keyboard::Key, float> keyTimers_;
    float repeatDelay_ = 0.2f;
    float repeatInterval_ = 0.05f;
};

} // namespace retris
