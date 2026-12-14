#pragma once
#include <iostream>
#include <array>
#include "contents.h"

class GimmickInfomation
{
public:
	enum class GimmickType
	{
		none,
		red,
		blue,
		yellow,
		wall
	};

private:
	using Gimmick = std::array<std::array<GimmickType, upperWidth>, upperHeight>;
	Gimmick GimmickData{};

public:
	//最初にステージ番号を受け取って配列にセットする
	void StageGimmickData(int stageNum)
	{
		SetGimmickInfo(stageNum);
	}

	//ギミックのゲッター
	//StageGimmickDataでギミックをセットした後でupperGimmickにいれる
	GimmickType GetGimmickInfo(int x, int y)const
	{
		return GimmickData[y][x];
	}

private:
	//ステージによってギミックを変える
	void SetGimmickInfo(int stageNum);
};