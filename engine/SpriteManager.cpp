#include "SpriteManager.h"

namespace ECSEngine {

    SpriteManager::SpriteManager()
    {
        sf::Image blankSheet({8192, 8192}, sf::Color::Transparent);
        if (!mTexture.loadFromImage(blankSheet))
        {
            throw std::runtime_error("Master sprite sheet failed to load.");
        }
    }

/// @brief Given a texturePath and a sourceRect, checks if the texturePath is already registered. If so, adds the new sprite based on the
///        provided sourceRect. If not seen, registers the new texture to mTextures and then adds the new sprite based on the provied
///        sourceRect. Stores these sprites in mSprites to be used later. 
/// @param texturePath 
/// @param sourceRect 
/// @return Returns the spriteID, AKA the index in the vector mSprites of the newly created sprite. 
SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect)
{
    auto seen_image = mLoadedImages.find(texturePath);
    if (seen_image == mLoadedImages.end())
    {
        sf::Image image;
        if (!image.loadFromFile(texturePath))
        {
            throw std::runtime_error("Image failed to load: " + texturePath);
        }
        seen_image = mLoadedImages.emplace(texturePath, std::move(image)).first;
    }

    const sf::Image& sourceImage = seen_image->second;

    int sourceX = static_cast<int>(sourceRect.topLeft.x);
    int sourceY = static_cast<int>(sourceRect.topLeft.y);
    int width = static_cast<int>(sourceRect.width);
    int height = static_cast<int>(sourceRect.height);

    const int padding = 1;
    int paddedWidth = width + padding;
    int paddedHeight = height + padding;

    const sf::Vector2u sheetSize = mTexture.getSize();

    if (mColMinX + paddedWidth > static_cast<int>(sheetSize.x))
    {
        mColMinX = 0;
        mRowMinY = mRowMaxY;
    }

    if (mRowMaxY = paddedHeight > static_cast<int>(sheetSize.y))
    {
        throw std::runtime_error("Sprite sheet is out of space.");
    }

    sf::Image subImage;
    subImage.resize(sf::Vector2u(static_cast<unsigned int>(width), static_cast<unsigned int>(height)));
    if (!subImage.copy(sourceImage, sf::Vector2u(0, 0), sf::IntRect({sourceX, sourceY}, {width, height})))
    {
        throw std::runtime_error("Failed to copy sprite from: " + texturePath);
    }

    mTexture.update(subImage, sf::Vector2u(static_cast<unsigned int>(mColMinX), static_cast<unsigned int>(mRowMaxY)));

    sf::Sprite sprite(mTexture);
    sprite.setTextureRect(sf::IntRect({mColMinX, mRowMaxY}, {width, height}));
    mSprites.push_back(std::move(sprite));

    mColMinX += paddedWidth;
    mRowMaxY = std::max(mRowMaxY, mRowMinY + paddedHeight);

    return mSprites.size() - 1;
    
    // auto seen_string = mTextures.find(texturePath);
    // if (seen_string != mTextures.end())
    // {
    //     sf::Sprite sprite(seen_string->second);
    //     sprite.setTextureRect(sf::IntRect({static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)}, {static_cast<int>(sourceRect.width), static_cast<int>(sourceRect.height)}));  //compile error
    //     mSprites.push_back(sprite);
    //     return mSprites.size() - 1;
    // }
    // else
    // {
    //     sf::Texture texture(texturePath);
    //     mTextures.insert({texturePath, texture});
    //     sf::Sprite sprite(mTextures.at(texturePath)); //texture not found error
    //     sprite.setTextureRect(sf::IntRect({static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)}, {static_cast<int>(sourceRect.width), static_cast<int>(sourceRect.height)}));  //compile error
    //     mSprites.push_back(sprite);
    //     return mSprites.size() - 1;
    // }
}

/// @brief Returns a reference to the given spriteID from the list mSprites. 
/// @param id 
/// @return Returns a sprite reference. 
sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    assert(mSprites.size() >= id);
    return mSprites.at(id);
}

}  // namespace ECSEngine
