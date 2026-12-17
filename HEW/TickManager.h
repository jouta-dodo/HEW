#pragma once
#include "CountJudgeMock.h"
class TickManager
{
private:
	int currentTick = 0;
	int tickLoopCount = 1;
	float tickTimer = 0.0f;
	const float tickInterval = 0.5f;
public:
	void Reset();
	void Update(float deltaTime, CountJudgeMock& judgeSystem);
	int GetCurrentTick() const;
	int GetTickLoopCount() const;
};