#include "Scene.h"
#include <utility>

std::unique_ptr<IScene> SceneManager::s_currentScene = nullptr;
std::unique_ptr<IScene> SceneManager::s_nextScene = nullptr;

void SceneManager::ChangeScene(IScene* nextScene)
{
	// —\–ñ‚·‚é‚¾‚¯B“ü‚ê‘Ö‚¦‚Æ Init ‚ÍŽŸ‚Ì Update ‚Ås‚¤B
	s_nextScene.reset(nextScene);
}

void SceneManager::Update()
{
	if (s_nextScene)
	{
		s_currentScene = std::move(s_nextScene);
		s_currentScene->Init();
	}

	if (s_currentScene)
	{
		s_currentScene->Update();
	}
}

void SceneManager::Draw()
{
	if (s_currentScene)
	{
		s_currentScene->Draw();
	}
}