#include "GimmickInformation.h"

void GimmickInfomation::SetGimmickInfo(int stageNum)
{
	constexpr auto none = GimmickType::none;
	constexpr auto red = GimmickType::red;
	constexpr auto blue = GimmickType::blue;
	constexpr auto yellow = GimmickType::yellow;
	constexpr auto wall = GimmickType::wall;

	switch (stageNum)
	{
	case 1:
		GimmickData =
		{
			{
				{none,none,none,none,none},
				{none,none,none,none,wall},
				{none,none,blue,none,none}
			}
		};
		break;
	case 2:
		GimmickData =
		{
			{
				{none,none,none,none,none},
				{none,none,none,none,none},
				{none,none,none,none,none}
			}
		};
		break;
	default:
		//stage‚É‚È‚¢”š‚ª—ˆ‚½‚ç‘S•”‚O‚ğ‚¢‚ê‚é
		for (auto& row : GimmickData)
		{
			row.fill(GimmickType::none);
		}
		break;
	}
}
