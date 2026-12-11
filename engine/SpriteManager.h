#pragma once

#include <unordered_map>
#include "vector"
#include <string>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/Image.hpp>

namespace ECSEngine {

using SpriteID = size_t;
/// @brief Manages the textures and sprites used by the engine.
///        Stores loaded images and registers sprites using a texture
///        filepath and source rectangle. Each registered sprite is
///        assigned a SpriteID which can be used to retrieve the sprite.
///        Also provides access to the texture used by the sprites.
class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    sf::Sprite& GetSprite(SpriteID id);
    sf::Texture& GetTexture() { return mTexture; }

private:
    int mRowMinY = 0;
    int mRowMaxY = 0;
    int mColMinX = 0;
    sf::Texture mTexture;
    std::unordered_map<std::string, sf::Image> mLoadedImages;
    //std::unordered_map<std::string, sf::Texture> mTextures;
    std::vector<sf::Sprite> mSprites;
};

}  // namespace ECSEngine
