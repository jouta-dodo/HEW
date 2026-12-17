#include "CountJudgeMock.h"
#include <iostream>
CountJudgeMock::CountJudgeMock()
{
    for (int x = 0; x < GRID_WIDTH; x++)
    {
        for (int y = 0; y < GRID_HEIGHT; y++)
        {
            boardGrid[x][y] = {
                FrameworkColor::None, false
            };
        }
    }
}
void CountJudgeMock::SetCompletedGrid(
    const BlockCell inputGrid[GRID_WIDTH][GRID_HEIGHT])
{
    for (int x = 0; x < GRID_WIDTH; x++)
    {
        for (int y = 0; y < GRID_HEIGHT; y++)
        {
            boardGrid[x][y] = inputGrid[x][y];
        }
    }
}
void CountJudgeMock::EvaluateColumn(int column)
{
    if (column < 0 || column >= GRID_WIDTH)
        return;

    // 前回の判定結果をリセット
    lastJudgedColorCount = 0;

    for (int y = 0; y < GRID_HEIGHT; y++)
    {
        if (!boardGrid[column][y].hasBlock)
            continue;

        FrameworkColor color = boardGrid[column][y].color;

        // 同じ色でもそのまま追加する
        if (lastJudgedColorCount < GRID_HEIGHT)
        {
            lastJudgedColors[lastJudgedColorCount] = color;
            lastJudgedColorCount++;
        }
    }
}