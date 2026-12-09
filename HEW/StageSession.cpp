#include "StageSession.h"

StageSession::StageSession(int index)
    : stageIndex(index)
{
    // ステージの配置は、CSVがあれば読み込み、失敗時は既定配置を使用する。
    bool layoutLoaded =
        stageGrid.LoadLayoutCSV("assets\\stage_layout.csv");

    if (!layoutLoaded)
    {
        layoutLoaded = stageGrid.LoadLayoutCSV(
            "..\\..\\assets\\stage_layout.csv");
    }

    if (!layoutLoaded)
    {
        stageGrid.Initialize();
    }

    // セーブデータから、取得済みのスターを復元する。
    saveData.Load();

    const StageSaveData& stageData =
        saveData.GetStageData(stageIndex);

    stageStarCollected = stageData.star1_action;
    clearStarCollected = stageData.star2_puzzle;
    tickStarCollected = stageData.star3_time;
}

int StageSession::CollectedStarCount() const
{
    return (stageStarCollected ? 1 : 0) +
        (clearStarCollected ? 1 : 0) +
        (tickStarCollected ? 1 : 0);
}

void StageSession::SaveProgress()
{
    StageSaveData& stageData =
        saveData.GetStageData(stageIndex);

    stageData.star1_action = stageStarCollected;
    stageData.star2_puzzle = clearStarCollected;
    stageData.star3_time = tickStarCollected;
    stageData.earnedStars = CollectedStarCount();
    stageData.isCleared = clearStarCollected;
    saveData.Save();
}