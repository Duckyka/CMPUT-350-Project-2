#pragma once

#include <bitset>
#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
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
