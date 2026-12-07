#pragma once

#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <unordered_map>

#include "Entity.h"

using EntityID = size_t;

namespace ECSEngine {

class ShaderManager
{
public:
	ShaderManager() = default;
	~ShaderManager() = default;
	void RegisterShader(const std::string &shaderPath, const std::string &shaderName);
	sf::Shader *GetShader(const std::string &shaderName);
private:
	std::unordered_map<std::string, sf::Shader> mShaders;
};

}  // namespace ECSEngine
