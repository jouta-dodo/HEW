#include "LayerManager.h"
#include<algorithm>

std::vector<LayerManager::DrawCommand> LayerManager::s_commands;

void LayerManager::Add(int order, std::function<void()> drawFunc)
{
	if (!drawFunc)return;
	s_commands.push_back({ order,std::move(drawFunc) });
}

void LayerManager::Add(Layer layer, std::function<void()>drawFunc)
{
	Add(static_cast<int>(layer), std::move(drawFunc));
}

void LayerManager::DrawAll()
{
	std::stable_sort
	(s_commands.begin(), s_commands.end(),
		[](const DrawCommand& a, const DrawCommand& b)
		{
			return a.order < b.order;
		}
	);

	for (const auto& cmd : s_commands)
	{
		cmd.func();
	}

	s_commands.clear();

}

void LayerManager::Clear()
{
	s_commands.clear();
}
