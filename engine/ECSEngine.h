#pragma once

#include <vector>
#include <chrono>
#include <bitset>
#include <memory>
#include <optional>
#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "ScoreComponent.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include "ShaderManager.h"
#include "Scene.h"

namespace ECSEngine {
/// @brief Provides an interface for accessing the engine's window,
///        creating and managing scenes, and retrieving the current
///        and previous keyboard input states.
/// @tparam Components Component types used by the engine.
template <typename... Components>
class EngineView {
public:
    virtual ~EngineView() = default;
    virtual WindowManager& GetWindowManager() = 0;

    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;

    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;
    virtual void PopScene() = 0;

    virtual const std::bitset<Key::ScanCount>& GetKeydown() const = 0;
    virtual const std::bitset<Key::ScanCount>& GetLastKeydown() const = 0;
};
/// @brief Manages the main execution of the ECS engine, including
///        the render window, active scenes and keyboard input states.
///        Runs the current scene each frame, processes window events,
///        and removes scenes when they finish executing. Also supports
///        toggling debug mode and pausing the game loop.
/// @tparam Components Component types used by the engine.
template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

    void Run();

    WindowManager& GetWindowManager() override {
        return mWindowManager;
    }
    std::shared_ptr<SceneView<Components...>> GetScene() override {
        if (mScenes.empty())
            return nullptr;
        return mScenes.back();
    }
    std::shared_ptr<SceneView<Components...>> MakeScene() override {
        return std::make_shared<ECSScene<Components...>>(mWindowManager);
    }
    void AddScene(std::shared_ptr<SceneView<Components...>> scene) override {
        mNewScenes.push_back(scene);
    }
    void PopScene() override {
        if (!mScenes.empty()) mScenes.pop_back();
    }
    const std::bitset<Key::ScanCount>& GetKeydown() const override {
        return mKeydown;
    }
    const std::bitset<Key::ScanCount>& GetLastKeydown() const override {
        return mLastKeydown;
    }

private:
    bool ProcessEvents();
    void DebugDraw();

    WindowManager mWindowManager;

    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;

    std::bitset<Key::ScanCount> mKeydown, mLastKeydown;

    // For debugging - pause and step the engine
    bool step;
    int debug;
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height, const std::string& name)
    : mWindowManager(width, height, name), step(false), debug(0) {
        mWindowManager.GetWindow()->setKeyRepeatEnabled(false);
        mWindowManager.GetWindow()->setFramerateLimit(60);
}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {}

/// @brief Executes the top scene and displays the window.
///        Has the option to toggle debug mode or pause the current loop as well. 
/// @tparam ...Components 
template <typename... Components>
void ECSEngine<Components...>::Run()
{
    while (mWindowManager.GetWindow()->isOpen() && (!mScenes.empty() || !mNewScenes.empty()))
    {
        for (auto& scene : mNewScenes)
            mScenes.push_back(scene);

        mNewScenes.clear();
        if (!ProcessEvents())
        {
            break;
        }
        if (!step)
        {
            mWindowManager.GetWindow()->clear(); // clear the previous frame

            auto scene = GetScene();

            if (scene->DoOneFrame(this) == kSceneDone && GetScene() == scene)
                PopScene();

            if (debug != 0) {
                DebugDraw();
            }
            mWindowManager.GetWindow()->display();
        }
    }
}

/// @brief Processes window events and records keyboard state.
///        Can toggle debug mode with F3 and pause the game loop with F4. 
/// @tparam ...Components 
/// @return Returns a bool. If true, continue the game loop. If false, the window was closed and the game will stop. 
template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    mLastKeydown = mKeydown;
    while(const std::optional<sf::Event> event = mWindowManager.GetWindow()->pollEvent()) 
    {
        if (event->is<sf::Event::Closed>())
        {
            mWindowManager.GetWindow()->close();
            return false;
        }
        if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            if (keyPressed->scancode == sf::Keyboard::Scancode::F3)
                debug = !debug;
            if (keyPressed->scancode == sf::Keyboard::Scancode::F4)
                step = !step;
        const size_t key = static_cast<size_t>(keyPressed->scancode);
        if (key < mKeydown.size())
            mKeydown.set(key);
        }
        else if (const auto* keyReleased = event->getIf<sf::Event::KeyReleased>())
        {
        const size_t key = static_cast<size_t>(keyReleased->scancode);
        if (key < mKeydown.size())
            mKeydown.reset(key);
        } 
    }
    
return true;}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw() {}

}  // namespace ECSEngine
