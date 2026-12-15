#include "input/InputManager.h"

#include <android/input.h>
#include <android/keycodes.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>

#include "graphics/Renderer.h"

namespace flora {

InputManager::InputManager() {
    frameEvents_.reserve(16);
}

void InputManager::resetState() {
    frameEvents_.clear();
    activePointerId_ = -1;
    primaryDown_ = false;
    justPressed_ = false;
    justReleased_ = false;
    backPressed_ = false;
}

void InputManager::poll(android_app* app, const Renderer& renderer) {
    frameEvents_.clear();
    justPressed_ = false;
    justReleased_ = false;

    if (!app) return;

    android_input_buffer* inputBuffer = android_app_swap_input_buffers(app);
    if (!inputBuffer) return;

    for (uint64_t i = 0; i < inputBuffer->motionEventsCount; ++i) {
        GameActivityMotionEvent& motionEvent = inputBuffer->motionEvents[i];
        int32_t action = motionEvent.action;
        int32_t maskedAction = action & AMOTION_EVENT_ACTION_MASK;
        uint32_t pointerIndex = static_cast<uint32_t>(
                (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)
                >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);

        if (pointerIndex >= motionEvent.pointerCount) {
            continue;
        }

        switch (maskedAction) {
            case AMOTION_EVENT_ACTION_DOWN:
            case AMOTION_EVENT_ACTION_POINTER_DOWN: {
                auto& p = motionEvent.pointers[pointerIndex];
                Vec2 vpos = renderer.screenToVirtual(
                        GameActivityPointerAxes_getX(&p),
                        GameActivityPointerAxes_getY(&p));
                frameEvents_.push_back({TouchAction::Down, p.id, vpos});

                if (!primaryDown_) {
                    primaryDown_ = true;
                    activePointerId_ = p.id;
                    primaryPos_ = vpos;
                    justPressed_ = true;
                    pressPos_ = vpos;
                }
                break;
            }

            case AMOTION_EVENT_ACTION_MOVE: {
                for (uint32_t idx = 0; idx < motionEvent.pointerCount; ++idx) {
                    auto& p = motionEvent.pointers[idx];
                    Vec2 vpos = renderer.screenToVirtual(
                            GameActivityPointerAxes_getX(&p),
                            GameActivityPointerAxes_getY(&p));
                    frameEvents_.push_back({TouchAction::Move, p.id, vpos});
                    if (primaryDown_ && p.id == activePointerId_) {
                        primaryPos_ = vpos;
                    }
                }
                break;
            }

            case AMOTION_EVENT_ACTION_UP:
            case AMOTION_EVENT_ACTION_POINTER_UP:
            case AMOTION_EVENT_ACTION_CANCEL: {
                auto& p = motionEvent.pointers[pointerIndex];
                Vec2 vpos = renderer.screenToVirtual(
                        GameActivityPointerAxes_getX(&p),
                        GameActivityPointerAxes_getY(&p));
                frameEvents_.push_back({TouchAction::Up, p.id, vpos});

                if (primaryDown_ && (p.id == activePointerId_ || maskedAction == AMOTION_EVENT_ACTION_CANCEL)) {
                    primaryDown_ = false;
                    activePointerId_ = -1;
                    primaryPos_ = vpos;
                    if (maskedAction != AMOTION_EVENT_ACTION_CANCEL) {
                        justReleased_ = true;
                        releasePos_ = vpos;
                    }
                }
                break;
            }

            default:
                break;
        }
    }
    android_app_clear_motion_events(inputBuffer);

    for (uint64_t i = 0; i < inputBuffer->keyEventsCount; ++i) {
        GameActivityKeyEvent& keyEvent = inputBuffer->keyEvents[i];
        if (keyEvent.keyCode == AKEYCODE_BACK && keyEvent.action == AKEY_EVENT_ACTION_UP) {
            backPressed_ = true;
        }
    }
    android_app_clear_key_events(inputBuffer);
}

bool InputManager::consumeBackPressed() {
    if (backPressed_) {
        backPressed_ = false;
        return true;
    }
    return false;
}

} // namespace flora
