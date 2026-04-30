#include "Level.h"

#include "../GameObjects/BoundaryObject.h"
#include "../GameObjects/Enemy.h"
#include "../Engine/ErrorLogger.h"
#include "../GameObjects/FuelPump.h"
#include "../Engine/ObjectManager.h"
#include "../GameObjects/PickUp.h"
#include "../GameObjects/Player.h"
#include "../GameObjects/Scene.h"
#include "../Layers/TileLayer.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <utility>

namespace
{
	std::string Trim(const std::string& value)
	{
		auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char c) { return std::isspace(c); });
		auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char c) { return std::isspace(c); }).base();

		if (first >= last)
		{
			return "";
		}

		return std::string(first, last);
	}

	std::vector<std::string> SplitCsvLine(const std::string& line)
	{
		std::vector<std::string> values;
		std::stringstream stream(line);
		std::string value;

		while (std::getline(stream, value, ','))
		{
			values.push_back(Trim(value));
		}

		return values;
	}

	std::string ValueAt(const std::vector<std::string>& row, size_t index)
	{
		if (index >= row.size())
		{
			return "";
		}

		return row[index];
	}

	int IntAt(const std::vector<std::string>& row, size_t index, int defaultValue = 0)
	{
		const std::string value = ValueAt(row, index);
		if (value.empty())
		{
			return defaultValue;
		}

		return std::stoi(value);
	}

	double DoubleAt(const std::vector<std::string>& row, size_t index, double defaultValue = 0.0)
	{
		const std::string value = ValueAt(row, index);
		if (value.empty())
		{
			return defaultValue;
		}

		return std::stod(value);
	}

	bool BoolAt(const std::vector<std::string>& row, size_t index, bool defaultValue = false)
	{
		std::string value = ValueAt(row, index);
		std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

		if (value.empty())
		{
			return defaultValue;
		}

		return value == "TRUE" || value == "1" || value == "YES";
	}

	Vector2D PositionAt(const std::vector<std::string>& row)
	{
		return Vector2D(DoubleAt(row, 1), DoubleAt(row, 2));
	}
}

Level::Level(int levelNumber, std::string fileName)
	: m_levelNumber(levelNumber),
	m_fileName(std::move(fileName))
{
}

bool Level::LoadLevel()
{
	std::ifstream file(m_fileName);
	if (!file.is_open())
	{
		ErrorLogger::Write("Unable to open level config: " + m_fileName);
		return false;
	}

	ConfigSection section = ConfigSection::None;
	std::string line;

	while (std::getline(file, line))
	{
		std::vector<std::string> row = SplitCsvLine(line);
		if (row.empty() || row[0].empty())
		{
			continue;
		}

		if (row[0] == "LAYER_TYPE")
		{
			section = ConfigSection::Layers;
			continue;
		}

		if (row[0] == "OBJECT_TYPE")
		{
			section = ValueAt(row, 12) == "PROJECTILE_SCALE" ? ConfigSection::Actors : ConfigSection::Objects;
			continue;
		}

		bool loaded = false;
		switch (section)
		{
		case ConfigSection::Layers:
			loaded = LoadLayer(row);
			break;
		case ConfigSection::Objects:
			loaded = LoadObject(row);
			break;
		case ConfigSection::Actors:
			loaded = LoadActor(row);
			break;
		default:
			break;
		}

		if (!loaded)
		{
			ErrorLogger::Write("Unable to load level row beginning with: " + row[0]);
			return false;
		}
	}

	return true;
}

bool Level::LoadLayer(const std::vector<std::string>& row)
{
	if (row[0] != "TILE")
	{
		return false;
	}

	Dimension2D rowsColumns{ IntAt(row, 3), IntAt(row, 4) };
	Dimension2D tileDimensions{ IntAt(row, 7), IntAt(row, 8) };
	Dimension2D tileSetDimensions{ IntAt(row, 10), IntAt(row, 11) };

	TileLayer layer(tileDimensions, rowsColumns, DoubleAt(row, 5, 1.0), ValueAt(row, 6), BoolAt(row, 12));
	layer.LoadTileSet(ValueAt(row, 9), tileSetDimensions);

	return layer.Load() == Result::SUCCESS;
}

bool Level::LoadObject(const std::vector<std::string>& row)
{
	const std::string type = row[0];
	const Vector2D position = PositionAt(row);
	const int width = IntAt(row, 3);
	const int height = IntAt(row, 4);
	const double scale = DoubleAt(row, 5, 1.0);

	if (type == "BOUNDARY" || type == "BOUNDARY_FINISH")
	{
		BoundaryObject* boundary = new BoundaryObject(type == "BOUNDARY" ? ObjectType::BOUNDARY : ObjectType::BOUNDARY_FINISH);
		boundary->Initialise(position, width, height);
		ObjectManager::instance.AddItem(boundary);
		return true;
	}

	const std::string image = ValueAt(row, 6);
	const double angle = DoubleAt(row, 7);

	if (type == "BACKGROUND")
	{
		Scene* scene = new Scene(ObjectType::BACKGROUND);
		scene->Initialise(image.c_str(), position, angle, scale);
		ObjectManager::instance.AddItem(scene);
		return true;
	}

	if (type == "PICKUP")
	{
		PickUp* pickup = new PickUp(ObjectType::PICK_UP);
		pickup->Initialise(image.c_str(), position, angle, scale);
		pickup->SetValue(IntAt(row, 11));
		ObjectManager::instance.AddItem(pickup);
		return true;
	}

	if (type == "FUEL_PUMP")
	{
		FuelPump* pump = new FuelPump(ObjectType::FUEL_PUMP);
		pump->Initialise(image.c_str(), position, angle, scale);
		pump->SetFuelValue(IntAt(row, 11));

		if (BoolAt(row, 12))
		{
			pump->SetFrameCount(IntAt(row, 13));
			pump->SetAnimationSpeed(DoubleAt(row, 14));
		}

		ObjectManager::instance.AddItem(pump);
		return true;
	}

	return false;
}

bool Level::LoadActor(const std::vector<std::string>& row)
{
	const std::string type = row[0];
	const Vector2D position = PositionAt(row);
	const double scale = DoubleAt(row, 5, 1.0);
	const std::string image = ValueAt(row, 6);
	const double angle = DoubleAt(row, 7);
	const double projectileScale = DoubleAt(row, 12, 1.0);
	const double projectileBearing = DoubleAt(row, 13);
	const Vector2D projectileOffset(DoubleAt(row, 14), DoubleAt(row, 15));
	const std::string projectileImage = ValueAt(row, 16);
	const double projectileLifetime = DoubleAt(row, 17, 1.0);
	const double projectileDelay = DoubleAt(row, 18, 1.0);
	const double projectileSpeed = DoubleAt(row, 19, 1.0);

	if (type == "ENEMY")
	{
		Enemy* enemy = new Enemy(ObjectType::ENEMY);
		enemy->Initialise(image.c_str(), position, angle, scale);
		enemy->FlipHorizontal(BoolAt(row, 8));
		enemy->FlipVertical(BoolAt(row, 9));
		enemy->SetScoreValue(IntAt(row, 11));
		enemy->LoadProjectiles(projectileLifetime, projectileOffset, projectileBearing, projectileDelay, projectileImage, projectileScale, projectileSpeed);
		ObjectManager::instance.AddItem(enemy);
		return true;
	}

	if (type == "PLAYER")
	{
		Player* player = new Player(ObjectType::PLAYER);
		player->Initialise(image.c_str(), position, angle, scale);
		player->LoadProjectiles(projectileLifetime, projectileOffset, projectileDelay, projectileImage, projectileScale, projectileSpeed);
		ObjectManager::instance.AddItem(player);
		return true;
	}

	return false;
}
