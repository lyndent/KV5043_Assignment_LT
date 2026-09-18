#include "Game.h"
#include "../Engine/HtCamera.h"
#include "../Engine/ObjectManager.h"
#include "GameManager.h"


void Game::StartOfProgram()
{
    // This makes the operating system's mouse pointer invisible
    // Usually best to use your own.
    HtMouse::instance.SetPointerVisiblity(false);
    m_timer.SetMinimumFrameTime(0.001);
    m_timer.SetMaximumFrameTime(0.05);
    m_timer.Mark();
    m_timer.Mark();

}

void Game::StartOfGame()
{
    GameManager::instance.StartGame();

}

void Game::Update(double frametime)
{
    ObjectManager::instance.UpdateAll(frametime);
    ObjectManager::instance.ProcessCollisions();
    ObjectManager::instance.RenderAll();
    GameManager::instance.Update(frametime);
    GameManager::instance.RenderGUI();
#ifdef _DEBUG
    ObjectManager::instance.CycleDebugObject();
    ObjectManager::instance.RenderDebug();
#endif
    ObjectManager::instance.DeleteInactiveItems();

    // Draws all graphics to the screen. Best not to remove this line.
    HtGraphics::instance.Present();
}

void Game::OnSuspend()
{

}

void Game::OnResume()
{

}

void Game::EndOfGame()
{
    GameManager::instance.EndGame();
    ObjectManager::instance.DeleteAllObjects();
}

void Game::EndOfProgram()
{
    GameManager::instance.EndGame();
}
