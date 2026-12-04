#pragma once
#include<functional>
#include<vector>

////”š¬‚³‚¢‡‚É‰œ‚©‚çè‘O‚É©—R‚É’Ç‰Á‚à‰Â”\
enum class Layer :int
{
	Background = 0,
	Stage = 10,
	Object = 20,
	Player = 30,
	Effect = 40,
	UI = 100
};
class LayerManager
{
public:
	static void Add(int order, std::function<void()>drawFunc);

	static void Add(Layer layer, std::function<void()>drawFunc);

	static void DrawAll();

	static void Clear();

private:
	struct DrawCommand
	{
		int order;
		std::function<void()> func;
	};

	static std::vector<DrawCommand> s_commands;
};

