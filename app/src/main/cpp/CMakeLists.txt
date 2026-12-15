cmake_minimum_required(VERSION 3.22.1)

project("floratheexplorer")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(floratheexplorer SHARED
        main.cpp
        AndroidOut.cpp
        core/GameEngine.cpp
        core/GameStateManager.cpp
        graphics/TextureAsset.cpp
        graphics/Shader.cpp
        graphics/Renderer.cpp
        graphics/BitmapFont.cpp
        graphics/ParticleSystem.cpp
        assets/AssetManager.cpp
        audio/AudioManager.cpp
        storage/ProgressManager.cpp
        input/InputManager.cpp
        data/PlantCatalog.cpp
        ui/UIComponents.cpp
        agent/FloraAgentFSM.cpp
        agent/CompanionWidget.cpp
        learning/LearningController.cpp
        gameplay/RandomizationManager.cpp
        gameplay/MissionManager.cpp
        gameplay/GameplayController.cpp
        screens/ScreenManager.cpp
        screens/SplashScreen.cpp
        screens/MainMenuScreen.cpp
        screens/LearningCategoryScreen.cpp
        screens/PlantLearningScreen.cpp
        screens/PlayMenuScreen.cpp
        screens/StageSelectionScreen.cpp
        screens/MissionIntroScreen.cpp
        screens/GameplayScreen.cpp
        screens/StageResultsScreens.cpp
        screens/SettingsScreen.cpp)

target_include_directories(floratheexplorer PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR})

# Searches for a package provided by the game activity dependency
find_package(game-activity REQUIRED CONFIG)

# Forces the linker to keep the JNI entry point for GameActivity
set(CMAKE_SHARED_LINKER_FLAGS
        "${CMAKE_SHARED_LINKER_FLAGS} -u Java_com_google_androidgamesdk_GameActivity_initializeNativeCode")

target_link_libraries(floratheexplorer
        game-activity::game-activity_static
        EGL
        GLESv3
        aaudio
        z
        jnigraphics
        android
        log)
