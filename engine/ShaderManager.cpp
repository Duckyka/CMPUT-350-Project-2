#include <cstdint>
#include "ShaderManager.h"
#include <algorithm>
#include <unordered_map>


namespace ECSEngine {

    void ShaderManager::RegisterShader(const std::string &shaderPath, const std::string &shaderName)
    {
        auto seen_string = mShaders.find(shaderName);
        if (seen_string != mShaders.end())
        {
            //Do nothing, shader is already registered
        }
        else
        {
            // Creates and inserts a new Fragment shader into the unordered map mShaders. 
            mShaders.try_emplace(shaderName, shaderPath, sf::Shader::Type::Fragment);
        }
    }

	sf::Shader* ShaderManager::GetShader(const std::string &shaderName)
    {
        return &mShaders.at(shaderName);
    }

}  // namespace ECSEngine
