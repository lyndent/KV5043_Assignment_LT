#pragma once

#include <string>
#include <vector>

class Level
{
public:
	Level(int levelNumber, std::string fileName);

	bool LoadLevel();

private:
	enum class ConfigSection
	{
		None,
		Layers,
		Objects,
		Actors
	};

	bool LoadLayer(const std::vector<std::string>& row);
	bool LoadObject(const std::vector<std::string>& row);
	bool LoadActor(const std::vector<std::string>& row);

	int m_levelNumber;
	std::string m_fileName;
};
