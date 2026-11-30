#pragma once
#include "BlockData.h"

class CountJudgeMock
{
private:
    static constexpr int MAX_JUDGED_COLORS = GRID_HEIGHT; // 必要に応じて適切な上限に変更

    BlockCell boardGrid[GRID_WIDTH][GRID_HEIGHT];
    int lastJudgedColorCount = 0;
    FrameworkColor lastJudgedColors[MAX_JUDGED_COLORS]{};

public:
    CountJudgeMock();

    void SetCompletedGrid(const BlockCell inputGrid[GRID_WIDTH][GRID_HEIGHT]);
    void EvaluateColumn(int tick); // 内部で lastJudged* を更新する場合は const を外す
    BlockCell GetActiveCell(int y) const;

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