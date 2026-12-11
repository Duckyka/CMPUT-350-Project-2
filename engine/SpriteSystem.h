#pragma once

#include <bitset>
#include <unordered_map>
#include <chrono>
#include <algorithm>

#include "CameraComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/RenderStates.hpp>

namespace ECSEngine {

/// @brief For all valid SpriteComponents, gets the corresponding sprite texture based off of the spriteComponent and draws this to the window. 
/// @tparam ...Components 
template <typename... Components>
class SpriteSystem : public System<Components...> {
private: 
    const std::chrono::steady_clock::time_point mStartTime = std::chrono::steady_clock::now();
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override
    {
        const auto now = std::chrono::steady_clock::now();
        const std::chrono::duration<float, std::milli> elapsedMs = now - mStartTime;

        constexpr float cyclePeriodMs = 3000.0f;
        const float normalizedTime = std::fmod(elapsedMs.count(), cyclePeriodMs) / cyclePeriodMs;

        auto& entityManager = scene->GetEntityManager(); // get the entity manager
        auto& spriteStorage = entityManager.template GetComponentStorage<SpriteComponent>();
        auto& locations = entityManager.template  GetComponentStorage<LocationComponent>();
        auto& window = scene->GetWindowManager();
        auto& shaderManager = scene->GetShaderManager();
        sf::VertexArray batch(sf::PrimitiveType::Triangles);
        std::string batchShaderName;

        auto drawBatch = [&]() {
            if (batch.getVertexCount() == 0) return;

            sf::RenderStates states;
            states.texture = &scene->GetSpriteManager().GetTexture();

            if (!batchShaderName.empty()) {
                sf::Shader* shader = shaderManager.GetShader(batchShaderName);
                shader->setUniform("u_time", normalizedTime);
                shader->setUniform("spriteTexture", sf::Shader::CurrentTexture);
                states.shader = shader;
            }

            window.GetWindow()->draw(batch, states);
            batch.clear();
        };
        for (size_t i = 0; i < spriteStorage.mStorage.size(); i++)
        {
            if (spriteStorage.mValid[i] != 0) {
                SpriteComponent& sprite = spriteStorage.mStorage[i];

                if (sprite.frameNum > 1)
                {
                    if (sprite.frameCounterCurr == sprite.frameCounterMax)
                    {
                        sprite.frameCounterCurr = 0;
                        if (sprite.spriteIndex == (sprite.frameNum - 1))
                        {
                            sprite.spriteIndex = 0;
                            sprite.textureID = sprite.mSpriteList.at(sprite.spriteIndex);
                        }
                        else
                        {
                            sprite.spriteIndex++;
                            sprite.textureID = sprite.mSpriteList.at(sprite.spriteIndex);
                        }
                    }
                }

                //std::cout << sprite.spriteIndex << "\n"; //DO NOT REMOVE THIS LINE, IT FIXES THE FRAMERATE ISSUE FOR SOME REASON


                sf::Sprite spriteObject = scene->GetSpriteManager().GetSprite(sprite.textureID);
                Rect bounds = sprite.bounds;  //copy box
                if (i < locations.mValid.size() && locations.mValid[i]) {  //if location valid
                    bounds.topLeft.x += locations.mStorage[i].loc.x;    //add x coord
                    bounds.topLeft.y += locations.mStorage[i].loc.y;    //add y coord
                }
                if (sprite.worldSpace) { //if in world
                    bounds = window.WorldToWindow(bounds, sprite.parallaxScale); //convert coords to world
                }
                const auto local = spriteObject.getLocalBounds(); //get sprite bounds
                if (local.size.x <= 0.f || local.size.y <= 0.f) continue; //if invalid, skip
                                if (sprite.shaderName != batchShaderName) {
                    drawBatch();
                    batchShaderName = sprite.shaderName;
                }

                const auto textureRect = spriteObject.getTextureRect();
                // Screen-space coordinates
                const float x = bounds.topLeft.x;
                const float y = bounds.topLeft.y;
                const float right = x + bounds.width;
                const float bottom = y + bounds.height;
                // Shared sprite sheet coordinates
                const float u = static_cast<float>(textureRect.position.x);
                const float v = static_cast<float>(textureRect.position.y);
                const float uRight = u + textureRect.size.x;
                const float vBottom = v + textureRect.size.y;
                // First triangle
                batch.append({{x, y}, sf::Color::White, {u, v}});
                batch.append({{x, bottom}, sf::Color::White, {u, vBottom}});
                batch.append({{right, bottom}, sf::Color::White, {uRight, vBottom}});
                // Second triangle
                batch.append({{x, y}, sf::Color::White, {u, v}});
                batch.append({{right, bottom}, sf::Color::White, {uRight, vBottom}});
                batch.append({{right, y}, sf::Color::White, {uRight, v}});

                sprite.frameCounterCurr++;
            }
        }

        drawBatch();
        return kContinue;
    }
};

}  // namespace ECSEngine
