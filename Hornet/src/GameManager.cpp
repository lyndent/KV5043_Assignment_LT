#include "GameManager.h"

#include "../Engine/ErrorLogger.h"
#include "../Engine/HtCamera.h"
#include "../Engine/HtGraphics.h"
#include "../Engine/ObjectManager.h"
#include "Level.h"

#include <fstream>
#include <iomanip>
#include <sstream>

GameManager GameManager::instance;

namespace
{
	const int LEVEL_TIMER = 120;
	const double NEXT_LEVEL_DELAY = 3.0;
	const std::string LEVEL_LIST_CONFIG = "../Program/assets/Levels_conf.csv";
	const char CSV_DELIMITER = ',';
}

GameManager::GameManager()
	: m_playerScore(0),
	m_playerDamage(0),
	m_playerAmmunition(100),
	m_playerFuel(100),
	m_playerKilled(false),
	m_currentLevel(nullptr),
	m_currentLevelNumber(0),
	m_nextLevelTimer(NEXT_LEVEL_DELAY),
	m_playerHasObject(false),
	m_playerIsFinished(false)
{
}

GameManager::~GameManager()
{
	delete m_currentLevel;
}

void GameManager::StartGame()
{
	m_playerScore = 0;
	m_playerDamage = 0;
	m_playerAmmunition = MAX_AMMUNITION;
	m_playerFuel = MAX_FUEL;
	m_playerKilled = false;
	m_playerHasObject = false;
	m_playerIsFinished = false;
	m_currentLevelNumber = 0;
	m_nextLevelTimer = NEXT_LEVEL_DELAY;

	if (LoadLevelList(LEVEL_LIST_CONFIG))
	{
		LoadNextLevel();
	}
}

void GameManager::StartLevel()
{
	if (m_levelFiles.empty())
	{
		LoadLevelList(LEVEL_LIST_CONFIG);
	}

	if (m_currentLevelNumber == 0)
	{
		LoadNextLevel();
	}
	else
	{
		SetLevel(m_currentLevelNumber, m_levelFiles[m_currentLevelNumber - 1]);
	}
}

bool GameManager::LoadLevel(int levelNumber, const std::string& fileName)
{
	m_currentLevel = new Level(levelNumber, fileName);
	if (m_currentLevel && m_currentLevel->LoadLevel())
	{
		m_levelTimer = Timer(LEVEL_TIMER);
		m_levelTimer.Start();
		return true;
	}

	ErrorLogger::Write("Unable to load the level from file: " + fileName);
	delete m_currentLevel;
	m_currentLevel = nullptr;
	return false;
}

bool GameManager::SetLevel(int levelNumber, const std::string& fileName)
{
	delete m_currentLevel;
	m_currentLevel = nullptr;
	ObjectManager::instance.DeleteAllObjects();
	ResetLevelState();
	m_currentLevelNumber = levelNumber;
	return LoadLevel(levelNumber, fileName);
}

void GameManager::Update(double frametime)
{
	m_levelTimer.Update();

	if (m_playerIsFinished && HasNextLevel())
	{
		m_nextLevelTimer -= frametime;

		if (m_nextLevelTimer <= 0.0)
		{
			LoadNextLevel();
		}
	}
}

void GameManager::RenderGUI()
{
	HtCamera::instance.UseCamera(false);

	if (m_playerHasObject)
	{
		DisplayObjectIcon();
	}

	if (m_playerIsFinished)
	{
		m_levelTimer.Stop();
		DisplayLevelComplete();
	}
	else
	{
		DisplayScore();
		DisplayTime();

		if (m_levelTimer.getTimeRemaining() == 0 || m_playerKilled)
		{
			DisplayGameOver();
		}
	}

	HtCamera::instance.UseCamera(true);
}

void GameManager::EndLevel()
{
	delete m_currentLevel;
	m_currentLevel = nullptr;
	m_currentLevelNumber = 0;
}

void GameManager::EndGame()
{
	EndLevel();
	std::vector<std::string>().swap(m_levelFiles);
}

void GameManager::HandleEvent(Event evt)
{
}

bool GameManager::LoadLevelList(const std::string& fileName)
{
	std::ifstream configFile(fileName);

	if (!configFile.is_open())
	{
		ErrorLogger::Write("Unable to open level list file: " + fileName);
		return false;
	}

	m_levelFiles.clear();

	std::string line;
	while (std::getline(configFile, line))
	{
		if (line.empty() || line == "LEVEL,CONFIG")
		{
			continue;
		}

		std::stringstream stringStream(line);
		std::string levelNumber;
		std::string levelFile;

		std::getline(stringStream, levelNumber, CSV_DELIMITER);
		std::getline(stringStream, levelFile, CSV_DELIMITER);

		if (!levelFile.empty())
		{
			m_levelFiles.push_back(levelFile);
		}
	}

	configFile.close();

	if (m_levelFiles.empty())
	{
		ErrorLogger::Write("The level list does not contain any level files: " + fileName);
		return false;
	}

	return true;
}

bool GameManager::LoadNextLevel()
{
	if (!HasNextLevel())
	{
		return false;
	}

	return SetLevel(m_currentLevelNumber + 1, m_levelFiles[m_currentLevelNumber]);
}

bool GameManager::HasNextLevel() const
{
	return m_currentLevelNumber < static_cast<int>(m_levelFiles.size());
}

void GameManager::ResetLevelState()
{
	m_playerDamage = 0;
	m_playerAmmunition = MAX_AMMUNITION;
	m_playerFuel = MAX_FUEL;
	m_playerKilled = false;
	m_playerHasObject = false;
	m_playerIsFinished = false;
	m_nextLevelTimer = NEXT_LEVEL_DELAY;
}

void GameManager::AddScore(int amount)
{
	UpdateScore(amount);
}

void GameManager::UpdateScore(int score)
{
	m_playerScore += score;
}

void GameManager::SetPlayerKilled(bool isDead)
{
	m_playerKilled = isDead;
}

void GameManager::SetPlayerScore(int score)
{
	m_playerScore = score;
}

void GameManager::SetPlayerAmmunition(int ammunition)
{
	m_playerAmmunition = ammunition;
}

void GameManager::SetPlayerDamage(int damage)
{
	m_playerDamage = damage;
}

void GameManager::SetPlayerFuel(int fuel)
{
	m_playerFuel = fuel;
}

void GameManager::SetPlayerHasObject(bool hasObject)
{
	m_playerHasObject = hasObject;
}

void GameManager::SetPlayerIsFinished(bool isFinished)
{
	m_playerIsFinished = isFinished;
}

void GameManager::DisplayScore()
{
	HtGraphics::instance.WriteTextAligned(1000, 1000, "Score: ", HtGraphics::WHITE, 0, 1.25);
	HtGraphics::instance.WriteIntAligned(1200, 1000, m_playerScore, HtGraphics::WHITE, 0, 1.25);
}

void GameManager::DisplayTime()
{
	HtGraphics::instance.WriteTextAligned(1000, 900, "Time: ", HtGraphics::WHITE, 0, 1.25);

	const std::string timeFormatted = FormatTime(CalculateMinutesSeconds(m_levelTimer.getTimeRemaining()));
	HtGraphics::instance.WriteTextAligned(1200, 900, timeFormatted, HtGraphics::WHITE, 0, 1.25);
}

void GameManager::DisplayGameOver()
{
	HtGraphics::instance.WriteTextCentered(Vector2D(0, 300), "Game Over", HtGraphics::WHITE, 0, 0.0, 3.0);
	HtGraphics::instance.WriteTextCentered(Vector2D(0, 100), "Press Esc to go to the menu", HtGraphics::GREY, 0, 0.0, 2.0);
}

void GameManager::DisplayLevelComplete()
{
	HtGraphics::instance.WriteTextCentered(Vector2D(0, 300), "Level Complete", HtGraphics::WHITE, 0, 0.0, 5.0);

	if (HasNextLevel())
	{
		HtGraphics::instance.WriteTextCentered(Vector2D(0, 50), "Loading next level...", HtGraphics::GREY, 0, 0.0, 3.0);
		return;
	}

	const int finalScore = m_playerScore + (MAX_DAMAGE - m_playerDamage) + m_playerAmmunition + m_playerFuel + m_levelTimer.getTimeRemaining();

	HtGraphics::instance.WriteTextAligned(-660, 150, "Final Score: ", HtGraphics::DARKGREEN, 0, 4.0);
	HtGraphics::instance.WriteIntAligned(300, 150, finalScore, HtGraphics::DARKGREEN, 0, 4.0);
	HtGraphics::instance.WriteTextCentered(Vector2D(0, -200), "Press Esc to go to the menu", HtGraphics::GREY, 0, 0.0, 3.0);
}

void GameManager::DisplayObjectIcon()
{
	const PictureIndex objectIcon = HtGraphics::instance.LoadPicture("..\\Program\\assets\\GoalPickup.png");
	HtGraphics::instance.DrawAt(Vector2D(1100, 750), objectIcon);
}

std::tuple<int, int> GameManager::CalculateMinutesSeconds(int timeSeconds)
{
	return std::make_tuple(timeSeconds / 60, timeSeconds % 60);
}

std::string GameManager::FormatTime(std::tuple<int, int> minutesSeconds)
{
	std::ostringstream oss;
	oss << std::setw(2) << std::setfill('0') << std::get<0>(minutesSeconds) << ":";
	oss << std::setw(2) << std::setfill('0') << std::get<1>(minutesSeconds);
	return oss.str();
}
