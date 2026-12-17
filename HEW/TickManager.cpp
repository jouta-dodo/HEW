#include "TickManager.h"
#include <iostream>
void TickManager::Reset()
{
    currentTick = 0;
    tickTimer = 0.0f;
    tickLoopCount = 1;
}
void TickManager::Update(float deltaTime, CountJudgeMock& judgeSystem)
{
    tickTimer += deltaTime;

    if (tickTimer >= tickInterval)
    {
        tickTimer -= tickInterval;

        // 先に次のティックへ進める
        currentTick++;

        if (currentTick > GRID_WIDTH)
        {
            currentTick = 1;
            tickLoopCount++;
        }

        // 今画面に表示されているティックを判定
        judgeSystem.EvaluateColumn(currentTick - 1);
    }
}

int TickManager::GetCurrentTick() const
{
    return currentTick;
}
int TickManager::GetTickLoopCount() const
{
    return tickLoopCount;
}