#include "InputHandler.hpp"

namespace retris {

void InputHandler::bind(SDL_Keycode key, Action action) {
    bindings_[key] = action;
}

void InputHandler::handleEvent(const SDL_Event& event) {
    if (event.type == SDL_KEYDOWN) {
        auto it = bindings_.find(event.key.keysym.sym);
        if (it != bindings_.end()) {
            it->second();
            keyTimers_[event.key.keysym.sym] = 0;
        }
    }
}

void InputHandler::update() {
    // Handle continuous presses for movement
    const Uint8* state = SDL_GetKeyboardState(nullptr);
    for (auto& [key, timer] : keyTimers_) {
        if (state[SDL_GetScancodeFromKey(key)]) {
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
