#pragma once

#include "EntityManager.h"
#include "WindowManager.h"
#include "SystemManager.h"
#include "SoundManager.h"
#include "SpriteManager.h"
#include "ShaderManager.h"

namespace ECSEngine {
/// @brief Determines whether the scene should continue running or end.
enum tSceneReturn {kSceneContinue, kSceneDone};

/// @brief Base class providing access to the scene's managers and frame execution.
/// @tparam Components Component types used by the scene.
template <typename... Components>
class SceneView {
public:
    virtual ~SceneView() = default;

    virtual EntityManager<Components...>& GetEntityManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;
    virtual SystemManager<Components...>& GetSystemManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual SoundManager& GetSoundManager() = 0;
    virtual ShaderManager& GetShaderManager() = 0;
    /// @brief Runs one frame of the scene.
    /// @param engine Pointer to the engine.
    /// @return tSceneReturn state.
    virtual tSceneReturn DoOneFrame(EngineView<Components...>* engine) = 0;
};
/// @brief Stores the scene's managers and handles frame execution.
/// @tparam Components Component types used by the scene.
template <typename... Components>
class ECSScene : public SceneView<Components...> {
public:
    /// @brief Constructs a scene using an existing render window.
    /// @param windowManager Window manager containing the render window.
    explicit ECSScene(WindowManager& windowManager) : mWindowManager(windowManager.GetWindow()) {}
    EntityManager<Components...>& GetEntityManager() override {return mEntityManager;}
    WindowManager& GetWindowManager() override {return mWindowManager;}
    SystemManager<Components...>& GetSystemManager() override { return mSystemManager;}
    SpriteManager& GetSpriteManager() override {return mSpriteManager;}
    SoundManager& GetSoundManager() override {return mSoundManager;}
    ShaderManager& GetShaderManager() override {return mShaderManager;}
    /// @brief Runs the scene's systems for one frame.
    /// @param engine Pointer to the engine.
    /// @return kSceneDone if a system requests an exit, otherwise kSceneContinue.
    [[nodiscard]] tSceneReturn DoOneFrame(
        EngineView<Components...>* engine) override {
        if (mSystemManager.Run(engine, this) == kExit) 
            return kSceneDone;
        return kSceneContinue;
    }
private:
    WindowManager mWindowManager;
    EntityManager<Components...> mEntityManager;
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    ShaderManager mShaderManager;
    SystemManager<Components...> mSystemManager;
};

}  // namespace ECSEngine