#include <jni.h>

#include <game-activity/GameActivity.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>

#include "AndroidOut.h"
#include "core/GameEngine.h"

extern "C" {

static void handle_cmd(android_app* pApp, int32_t cmd) {
    if (!pApp || !pApp->userData) return;
    auto* engine = reinterpret_cast<flora::GameEngine*>(pApp->userData);
    engine->handleAppCommand(cmd);
}

static bool motion_event_filter_func(const GameActivityMotionEvent* motionEvent) {
    auto sourceClass = motionEvent->source & AINPUT_SOURCE_CLASS_MASK;
    return (sourceClass == AINPUT_SOURCE_CLASS_POINTER ||
            sourceClass == AINPUT_SOURCE_CLASS_JOYSTICK);
}

void android_main(struct android_app* pApp) {
    aout << "Flora the Explorer: starting android_main" << std::endl;

    flora::GameEngine engine(pApp);
    pApp->userData = &engine;
    pApp->onAppCmd = handle_cmd;

    android_app_set_motion_event_filter(pApp, motion_event_filter_func);

    while (!pApp->destroyRequested) {
        bool done = false;
        while (!done) {
            int events = 0;
            android_poll_source* pSource = nullptr;
            int result = ALooper_pollOnce(
                    0,
                    nullptr,
                    &events,
                    reinterpret_cast<void**>(&pSource));
            switch (result) {
                case ALOOPER_POLL_TIMEOUT:
                case ALOOPER_POLL_WAKE:
                    done = true;
                    break;
                case ALOOPER_EVENT_ERROR:
                    aout << "ALooper_pollOnce returned an error" << std::endl;
                    done = true;
                    break;
                case ALOOPER_POLL_CALLBACK:
                    break;
                default:
                    if (pSource) {
                        pSource->process(pApp, pSource);
                    }
                    break;
            }
        }

        if (!pApp->destroyRequested) {
            engine.stepFrame();
        }
    }

    pApp->userData = nullptr;
    aout << "Flora the Explorer: exiting android_main cleanly" << std::endl;
}

} // extern "C"
