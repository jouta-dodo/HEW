#pragma once
#include <iostream>
#include <array>
#include "contents.h"

//ステージごとのギミックを管理するクラス
class GimmickInfomation
{
public:
	enum class GimmickType
	{
		none,	//何もない
		red,	//赤色
		blue,	//青色
		yellow,	//黄色
		wall	//壁
	};

private:
	//ギミックを管理する2次元配列
	using Gimmick = std::array<std::array<GimmickType, upperWidth>, upperHeight>;
	//ステージのギミックをの情報を保持する配列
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
	//ステージ番号に応じてギミックを変更する
	void SetGimmickInfo(int stageNum);
};