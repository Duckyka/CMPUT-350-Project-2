#include <cstdint>
#include "ShaderManager.h"
#include <algorithm>
#include <unordered_map>
#include <filesystem>
#include <cassert>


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
            mShaders.try_emplace(shaderName, std::filesystem::path(shaderPath), sf::Shader::Type::Fragment);
        }
    }

	sf::Shader* ShaderManager::GetShader(const std::string &shaderName)
    {
        
        assert(mShaders.find(shaderName) != mShaders.end());
        auto index = mShaders.find(shaderName);
        return &index->second;
    }

}  // namespace ECSEngine
