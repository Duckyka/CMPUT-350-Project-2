#pragma once

#include <vector>
// #include "ECSEngine.h"
#include <iostream>
#include <memory>
#include <string>
#include <utility>

namespace ECSEngine {

/// @brief Determines whether system execution should continue or exit.
enum tSystemReturn { kContinue, kExit }; 

template <typename... Components>
class EngineView;
template <typename... Components>
class SceneView;
/// @brief Base class for all systems in the engine.
/// @tparam ...Components Component types used by the engine.
template <typename... Components>
class System {
public:
    virtual ~System() = default;
    virtual tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) = 0;
    virtual const std::string& GetName() const = 0;
};
/// @brief Runs the system's functionality.
/// @param engine Pointer to the engine.
/// @param scene Pointer to the current scene.
/// @return tSystemReturn state.
template <typename... Components>
class SystemManager {
public:
    tSystemReturn Run(EngineView<Components...>* engine,
                    SceneView<Components...>* scene)
    {
        for (auto& system : mSystems) {
            if (system->Run(engine, scene) == kExit) {
                std::cout << system->GetName()
                        << " requested exit from system manager\n";
                return kExit;
            }
        }
        return kContinue;
    }
    void AddSystem(std::unique_ptr<System<Components...>>&& system) {
        mSystems.push_back(std::move(system));
    }
    void ClearSystems() { mSystems.clear(); } 

private:
    std::vector<std::unique_ptr<System<Components...>>> mSystems;
};

}  // namespace ECSEngine
