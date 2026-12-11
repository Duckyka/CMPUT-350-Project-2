#pragma once

#include <bitset>
#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {
/// @brief Stores the information needed to draw and animate an entity's
///        sprite, including its texture ID, bounds, coordinate space,
///        parallax scale and shader name. The sprite rectangle is relative
///        to the entity's location and requires a LocationComponent.
///        Animated sprites use frame counters and a list of sprite IDs
///        to keep track of the current animation frame.
class SpriteComponent {
public:
    SpriteID textureID;
    Rect bounds;
    bool worldSpace;  // If false, this sprite is drawn in screen space instead of world space
    float parallaxScale; // Or maybe the layer itself
    std::string shaderName = "";
    bool isAnimated = false;

    int frameCounterMax = 0;
    int frameCounterCurr = 0;
    int frameNum = 1;
    int spriteIndex = 0;
    std::vector<SpriteID> mSpriteList;

private:
};

}  // namespace ECSEngine
