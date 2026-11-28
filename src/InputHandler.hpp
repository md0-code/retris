#pragma once
#include <SDL.h>
#include <functional>
#include <map>

namespace retris {

class InputHandler {
public:
    using Action = std::function<void()>;

    void bind(SDL_Keycode key, Action action, bool repeat = false);
    void handleEvent(const SDL_Event& event);
    void update(float deltaTime);
    void resetRepeats();

    void setRepeatDelay(float delay) { repeatDelay_ = delay; }
    void setRepeatInterval(float interval) { repeatInterval_ = interval; }

private:
    std::map<SDL_Keycode, Action> bindings_;
    std::map<SDL_Keycode, float> keyTimers_;
    float repeatDelay_ = 0.2f;
    float repeatInterval_ = 0.05f;
};

} // namespace retris
