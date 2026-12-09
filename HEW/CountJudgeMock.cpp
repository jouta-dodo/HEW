#include "CountJudgeMock.h"
#include <iostream>

CountJudgeMock::CountJudgeMock()
{
    for (int x = 0; x < GRID_WIDTH; x++)
    {
        for (int y = 0; y < GRID_HEIGHT; y++)
        {
            boardGrid[x][y] = { FrameworkColor::None, false };
        }
    }
}

void CountJudgeMock::SetCompletedGrid(const BlockCell inputGrid[GRID_WIDTH][GRID_HEIGHT]) {
    for (int x = 0; x < GRID_WIDTH; x++) {
        for (int y = 0; y < GRID_HEIGHT; y++) {
            boardGrid[x][y] = inputGrid[x][y];
        }
    }
}

void CountJudgeMock::EvaluateColumn(int tick)
{
    const int targetColumn = tick - 1;
    lastJudgedColorCount = 0;

    if (targetColumn < 0 || targetColumn >= GRID_WIDTH)
    {
        return;
    }

    bool used[7] = {};   //FrameworkColorはNone〜Greenの7種

    for (int y = 0; y < GRID_HEIGHT; y++)
    {
        if (!boardGrid[targetColumn][y].hasBlock) continue;

        const FrameworkColor color = boardGrid[targetColumn][y].color;
        const int id = static_cast<int>(color);

        if (id < 0 || id >= 7 || used[id]) continue;
        used[id] = true;

        if (lastJudgedColorCount < MAX_JUDGED_COLORS)
        {
            lastJudgedColors[lastJudgedColorCount++] = color;
        }
    }
}

BlockCell CountJudgeMock::GetActiveCell(int y) const {
    if (y >= 0 && y < GRID_HEIGHT) {
        return boardGrid[0][y];
    }
    return { FrameworkColor::None, false };
}