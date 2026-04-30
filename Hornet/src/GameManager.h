#pragma once

#include "../Engine/Event.h"
#include "../Engine/Timer.h"

#include <string>
#include <tuple>
#include <vector>

class Level;

class GameManager
{
private:
	GameManager();
	~GameManager();
	GameManager(const GameManager& other) = delete;
	GameManager(GameManager&& other) = delete;

	void DisplayScore();
	void DisplayTime();
	void DisplayGameOver();
	void DisplayLevelComplete();
	void DisplayObjectIcon();
	bool LoadLevelList(const std::string& fileName);
	bool LoadNextLevel();
	bool HasNextLevel() const;
	void ResetLevelState();

	std::tuple<int, int> CalculateMinutesSeconds(int timeSeconds);
	std::string FormatTime(std::tuple<int, int> minutesSeconds);

	int m_playerScore;
	int m_playerDamage;
	int m_playerAmmunition;
	int m_playerFuel;
	bool m_playerKilled;
	Level* m_currentLevel;
	Timer m_levelTimer;
	std::vector<std::string> m_levelFiles;
	int m_currentLevelNumber;
	double m_nextLevelTimer;
	bool m_playerHasObject;
	bool m_playerIsFinished;

public:
	static GameManager instance;

	void StartGame();
	void StartLevel();
	void Update(double frametime);
	void RenderGUI();
	void EndLevel();
	void EndGame();
	void HandleEvent(Event evt);

	bool LoadLevel(int levelNumber, const std::string& fileName);
	bool SetLevel(int levelNumber, const std::string& fileName);

	void AddScore(int amount);
	void UpdateScore(int score);
	void SetPlayerKilled(bool isDead);
	void SetPlayerScore(int score);
	void SetPlayerAmmunition(int ammunition);
	void SetPlayerDamage(int damage);
	void SetPlayerFuel(int fuel);
	void SetPlayerHasObject(bool hasObject);
	void SetPlayerIsFinished(bool isFinished);

	int GetTimeRemaining() const { return m_levelTimer.getTimeRemaining(); }

	const int MAX_FUEL = 100;
	const int MAX_DAMAGE = 100;
	const int MAX_AMMUNITION = 100;
};
