#pragma once
#include "BlockData.h"

class CountJudgeMock
{
private:
    BlockCell boardGrid[GRID_WIDTH][GRID_HEIGHT];

    // ティックが最後に判定した色
    FrameworkColor lastJudgedColors[GRID_HEIGHT];
    int lastJudgedColorCount = 0;

public:
    CountJudgeMock();

    void SetCompletedGrid(
        const BlockCell inputGrid[GRID_WIDTH][GRID_HEIGHT]);

    void EvaluateColumn(int column);

    // 判定結果取得用
    int GetLastJudgedColorCount() const
    {
        return lastJudgedColorCount;
    }

    FrameworkColor GetLastJudgedColor(int index) const
    {
        if (index < 0 || index >= lastJudgedColorCount)
        {
            return FrameworkColor::None;
        }

        return lastJudgedColors[index];
    }
};
