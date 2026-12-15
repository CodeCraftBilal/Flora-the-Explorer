#ifndef FLORATHEEXPLORER_INPUT_INPUTMANAGER_H
#define FLORATHEEXPLORER_INPUT_INPUTMANAGER_H

#include <cstdint>
#include <vector>
#include "graphics/Types.h"

struct android_app;

namespace flora {

class Renderer;

enum class TouchAction {
    Down,
    Move,
    Up
};

struct TouchEvent {
    TouchAction action = TouchAction::Down;
    int32_t pointerId = 0;
    Vec2 pos{};
};

class InputManager {
public:
    InputManager();

    // Drains GameActivity input buffers and converts pointer positions to virtual 1280x720 space
    void poll(android_app* app, const Renderer& renderer);
    void resetState();

    const std::vector<TouchEvent>& events() const { return frameEvents_; }

    bool isPointerDown() const { return primaryDown_; }
    Vec2 pointerPos() const { return primaryPos_; }

    bool justPressed() const { return justPressed_; }
    Vec2 pressPos() const { return pressPos_; }

    bool justReleased() const { return justReleased_; }
    Vec2 releasePos() const { return releasePos_; }

    bool consumeBackPressed();

private:
    std::vector<TouchEvent> frameEvents_;
    int32_t activePointerId_ = -1;
    bool primaryDown_ = false;
    Vec2 primaryPos_{};

    bool justPressed_ = false;
    Vec2 pressPos_{};

    bool justReleased_ = false;
    Vec2 releasePos_{};

    bool backPressed_ = false;
};

} // namespace flora

#endif // FLORATHEEXPLORER_INPUT_INPUTMANAGER_H
