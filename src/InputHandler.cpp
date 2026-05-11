#include "InputHandler.hpp"

namespace retris {

void InputHandler::bind(sf::Keyboard::Key key, Action action) {
    bindings_[key] = action;
}

void InputHandler::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::KeyPressed) {
        auto it = bindings_.find(event.key.code);
        if (it != bindings_.end()) {
            it->second();
            keyTimers_[event.key.code] = 0;
        }
    }
}

void InputHandler::update() {
    // Handle continuous presses for movement
    for (auto& [key, timer] : keyTimers_) {
        if (sf::Keyboard::isKeyPressed(key)) {
            timer += 0.016f; // approximate delta for 60fps
            if (timer >= repeatDelay_) {
                auto it = bindings_.find(key);
                if (it != bindings_.end()) {
                    it->second();
                    timer = repeatDelay_ - repeatInterval_;
                }
            }
        } else {
            timer = 0;
        }
    }
}

} // namespace retris
