#include "GimmickInformation.h"

//ステージ番号に対応してギミックを配置する
void GimmickInfomation::SetGimmickInfo(int stageNum)
{
	//ギミックの名前を短く定義
	constexpr auto none = GimmickType::none;
	constexpr auto red = GimmickType::red;
	constexpr auto blue = GimmickType::blue;
	constexpr auto yellow = GimmickType::yellow;
	constexpr auto wall = GimmickType::wall;

	//ステージ番号によってギミックを切り替える
	switch (stageNum)
	{
	//ステージ1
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
	//ステージ2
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
		//stageにない数字が来たら全部０をいれる
		for (auto& row : GimmickData)
		{
			row.fill(GimmickType::none);
		}
		break;
	}
}
