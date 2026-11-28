#include "InputHandler.hpp"

namespace retris {

void InputHandler::bind(SDL_Keycode key, Action action, bool repeat) {
    bindings_[key] = action;
    if (repeat) keyTimers_[key] = -1.0f;
}

void InputHandler::handleEvent(const SDL_Event& event) {
    if (event.type == SDL_KEYUP) {
        auto timer = keyTimers_.find(event.key.keysym.sym);
        if (timer != keyTimers_.end()) timer->second = -1.0f;
    } else if (event.type == SDL_KEYDOWN && !event.key.repeat) {
        auto it = bindings_.find(event.key.keysym.sym);
        if (it != bindings_.end()) {
            it->second();
            auto timer = keyTimers_.find(event.key.keysym.sym);
            if (timer != keyTimers_.end()) timer->second = repeatDelay_;
        }
    }
}

void InputHandler::resetRepeats() {
    for (auto& entry : keyTimers_) entry.second = -1.0f;
}

void InputHandler::update(float deltaTime) {
    for (auto& [key, remaining] : keyTimers_) {
        if (remaining >= 0.0f) {
            remaining -= deltaTime;
            while (remaining <= 0.0f) {
                bindings_.at(key)();
                remaining += repeatInterval_;
            }
        }
    }
}

} // namespace retris
