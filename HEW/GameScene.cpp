#include "GameScene.h"
#include "StageSelectScene.h"

#include <iostream>

using namespace std;

GameScene::GameScene(int stageIndex)
    : stageIndex(stageIndex)
{
}

bool GameScene::IsOverlapping
(
    float x1,
    float y1,
    float w1,
    float h1,
    float x2,
    float y2,
    float w2,
    float h2)
{
    return x1 < x2 + w2 &&
           x1 + w1 > x2 &&
           y1 < y2 + h2 &&
           y1 + h1 > y2;
}

void GameScene::DrawDigit(
    int digit,
    float x,
    float y,
    float size,
    const ColorF& color)
{
    // スターの数を表示するための7セグメント表示。
    // 線の番号:
    // 0=上、1=右上、2=右下、3=下、
    // 4=左下、5=左上、6=中央
    static const bool segments[10][7] = {
        { true, true, true, true, true, true, false },
        { false, true, true, false, false, false, false },
        { true, true, false, true, true, false, true },
        { true, true, true, true, false, false, true },
        { false, true, true, false, false, true, true },
        { true, false, true, true, false, true, true },
        { true, false, true, true, true, true, true },
        { true, true, true, false, false, false, false },
        { true, true, true, true, true, true, true },
        { true, true, true, true, false, true, true }
    };

    if (digit < 0 || digit > 9)
    {
        return;
    }

    float thickness = size * 0.18f;
    float length = size;
    float half = size * 0.5f;

    if (segments[digit][0])
    {
        Graphics::DrawRect(
            x + thickness,
            y,
            length,
            thickness,
            color);
    }

    if (segments[digit][1])
    {
        Graphics::DrawRect(
            x + length,
            y + thickness,
            thickness,
            half,
            color);
    }

    if (segments[digit][2])
    {
        Graphics::DrawRect(
            x + length,
            y + half,
            thickness,
            half,
            color);
    }

    if (segments[digit][3])
    {
        Graphics::DrawRect(
            x + thickness,
            y + size,
            length,
            thickness,
            color);
    }

    if (segments[digit][4])
    {
        Graphics::DrawRect(
            x,
            y + half,
            thickness,
            half,
            color);
    }

    if (segments[digit][5])
    {
        Graphics::DrawRect(
            x,
            y + thickness,
            thickness,
            half,
            color);
    }

    if (segments[digit][6])
    {
        Graphics::DrawRect(
            x + thickness,
            y + half - thickness * 0.5f,
            length,
            thickness,
            color);
    }
}

void GameScene::DrawStarCount()
{
    const int collectedCount =
        (stageStarCollected ? 1 : 0) +
        (clearStarCollected ? 1 : 0) +
        (tickStarCollected ? 1 : 0);

    const float x = 24.0f;
    const float y = 24.0f;
    const float digitSize = 28.0f;
    const ColorF countColor(255, 215, 0);

    DrawDigit(
        collectedCount,
        x,
        y,
        digitSize,
        countColor);

    Graphics::DrawRect(
        x + 54.0f,
        y + 13.0f,
        24.0f,
        4.0f,
        Color::White);

    DrawDigit(
        3,
        x + 84.0f,
        y,
        digitSize,
        Color::White);
}

void GameScene::Init()
{
    std::cout << " パズルゲーム本体初期化 \n";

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

    texPlayer = Graphics::LoadTexture(L"assets\\tama.png");
    texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");

    player.Init(texPlayer);

    const StageGrid::Rect playerCell = stageGrid.GetPlayer();
    player.SetPos(
        stageGrid.ToWorldX(playerCell.x),
        stageGrid.ToWorldY(playerCell.y));

    player.SetGrounded(true);

    bo.Init(texWhite);
    cameraX = 0.0f;

    saveData.Load();

    const StageSaveData& stageData =
        saveData.GetStageData(stageIndex);

    stageStarCollected = stageData.star1_action;
    clearStarCollected = stageData.star2_puzzle;
    tickStarCollected = stageData.star3_time;
}

void GameScene::Update()
{
    bo.Update();

    // パズル配置フェーズここから下
    if (currentPhase == GamePhase::Setup)
    {
        player.UpdateGravity(
            PuzzleConstants::WindowWidth,
            720.0f);

        bool puzzleUpdated = false;

        puzzleUpdated = simulator.UpdateInput();

        bool isSpaceCurrent = Input::IsKeyHeld(Key::Space);

        if (isSpaceCurrent && !isSpacePressedLastFrame)
        {
            simulator.ToggleGrab();
            puzzleUpdated = true;
        }

        if (Input::IsKeyPressed(Key::C))
        {
            // Cキー：で現在選択中のブロックをブロック置き場に戻せるように。
            puzzleUpdated =
                simulator.ReturnHeldBlockToSource() || puzzleUpdated;
        }

        for (int sourceIndex = 0; sourceIndex < 6; sourceIndex++)
        {
            bo.SetSourceBlockVisible(
                sourceIndex,
                simulator.IsSourceBlockAvailable(sourceIndex));
        }

        isSpacePressedLastFrame = isSpaceCurrent;

        // パズルのリセット
        if ((GetAsyncKeyState('R') & 0x8000))
        {
            simulator.ResetBlocks();

            for (int sourceIndex = 0; sourceIndex < 6; sourceIndex++)
            {
                bo.SetSourceBlockVisible(sourceIndex, true);
            }

            puzzleUpdated = true;
        }

        //Eキーでパズル画面からアクション画面へ、テック開始
        if (Input::IsKeyPressed(Key::E))
        {
            currentPhase = GamePhase::Playing;
            tickManager.Reset();
            needsRedraw = true;

            system("cls");

            cout << " 【フェーズ: アクション・プレイ中】 \n";
            cout << "([E] キーで配置フェーズに戻ります)\n\n";
        }

        if (puzzleUpdated)
        {
            needsRedraw = true;
        }

        // 盤面データを判定システムへ同期
        BlockCell currentGrid[GRID_WIDTH][GRID_HEIGHT];

        simulator.GetCurrentGridData(currentGrid);
        judgeSystem.SetCompletedGrid(currentGrid);
    }
    // アクション操作・ティック中
    else if (currentPhase == GamePhase::Playing)
    {
        if (resultShown)
        {
            if (Input::IsKeyPressed(Key::Space))
            {
                SceneManager::ChangeScene(new StageSelectScene());
            }

            return;
        }

        player.Update(
            PuzzleConstants::WindowWidth,
            720.0f);

        cameraX = player.GetX() -
            PuzzleConstants::WindowWidth * 0.5f;

        if (cameraX < 0.0f)
        {
            cameraX = 0.0f;
        }

        float stageRight = 0.0f;
        const std::vector<StageGrid::Rect>& walls =
            stageGrid.GetWalls();

        for (size_t i = 0; i < walls.size(); ++i)
        {
            const StageGrid::Rect& wall = walls[i];
            const float wallRight =
                stageGrid.ToWorldX(wall.x) +
                stageGrid.ToWorldSize(wall.width);

            if (wallRight <= stageRight)
            {
                continue;
            }

            stageRight = wallRight;
        }

        if (walls.empty())
        {
            stageRight = PuzzleConstants::WorldWidth;
        }

        float maxCameraX =
            stageRight - PuzzleConstants::WindowWidth;

        if (maxCameraX < 0.0f)
        {
            maxCameraX = 0.0f;
        }

        if (cameraX > maxCameraX)
        {
            cameraX = maxCameraX;
        }

        //Rキー押したらリスタート
        bool rNow = (GetAsyncKeyState('R') & 0x8000) != 0;

        if (rNow && !rWasPressed)
        {
            player.SetPos(590.0f, 550.0f);
            player.SetVelocityY(0.0f);
            player.SetGrounded(true);
            player.SetDead(false);
        }

         rWasPressed = rNow;

        // ティック更新と現在列の判定
        tickManager.Update(
            1.0f / 60.0f,
            judgeSystem);

        // Qキーで配置フェーズへ戻る
        if ((GetAsyncKeyState('Q') & 0x8000))
        {
            const StageGrid::Rect playerCell = stageGrid.GetPlayer();

            currentPhase = GamePhase::Setup;
            player.SetPos(
                stageGrid.ToWorldX(playerCell.x),
                stageGrid.ToWorldY(playerCell.y));
            player.SetVelocityY(0.0f);
            player.SetGrounded(true);
            player.SetDead(false);
            cameraX = 0.0f;
            needsRedraw = true;
        }

        // スター1の取得判定
        {
            const StageGrid::Rect starCell = stageGrid.GetStar();
            const float starX = stageGrid.ToWorldX(starCell.x);
            const float starY = stageGrid.ToWorldY(starCell.y);
            const float starWidth = stageGrid.ToWorldSize(starCell.width);
            const float starHeight = stageGrid.ToWorldSize(starCell.height);

            if (!stageStarCollected &&
                IsOverlapping(
                    player.GetX(),
                    player.GetY(),
                    player.GetWidth(),
                    player.GetHeight(),
                    starX,
                    starY,
                    starWidth,
                    starHeight))
            {
                stageStarCollected = true;
                SaveStageProgress();
                std::cout << "\nスター1を獲得しました！\n";
            }
        }

        // ゴール判定
        {
            const StageGrid::Rect goalCell = stageGrid.GetGoal();
            const float goalX = stageGrid.ToWorldX(goalCell.x);
            const float goalY = stageGrid.ToWorldY(goalCell.y);
            const float goalWidth = stageGrid.ToWorldSize(goalCell.width);
            const float goalHeight = stageGrid.ToWorldSize(goalCell.height);

            if (!resultShown &&
                IsOverlapping(
                    player.GetX(),
                    player.GetY(),
                    player.GetWidth(),
                    player.GetHeight(),
                    goalX,
                    goalY,
                    goalWidth,
                    goalHeight))
            {
                clearStarCollected = true;

                if (tickManager.GetTickLoopCount() <= 5)
                {
                    tickStarCollected = true;
                }

                SaveStageProgress();
                resultShown = true;
            }
        }
    }
}

void GameScene::SaveStageProgress()
{
    StageSaveData& stageData =
        saveData.GetStageData(stageIndex);

    stageData.star1_action = stageStarCollected;
    stageData.star2_puzzle = clearStarCollected;
    stageData.star3_time = tickStarCollected;
    stageData.earnedStars =
        (stageStarCollected ? 1 : 0) +
        (clearStarCollected ? 1 : 0) +
        (tickStarCollected ? 1 : 0);
    stageData.isCleared = clearStarCollected;
    saveData.Save();
}

void GameScene::Draw()
{
    DrawStarCount();

    const StageGrid::Rect goalCell = stageGrid.GetGoal();

    // ゴールオブジェクト
    Graphics::DrawImage(
        stageGrid.ToWorldX(goalCell.x) - cameraX,
        stageGrid.ToWorldY(goalCell.y),
        stageGrid.ToWorldSize(goalCell.width),
        stageGrid.ToWorldSize(goalCell.height),
        texWhite,
        Color::Green);

    Graphics::DrawImage(
        -cameraX,
        650.0f,
        PuzzleConstants::WorldWidth,
        70.0f,
        texWhite,
        ColorF(0.3f, 0.3f, 0.3f, 1.0f));

    player.Draw(cameraX);

    if (currentPhase == GamePhase::Setup)
    {
        bo.Draw();
    }

    // ======================================
    // ティック判定色によるステージブロック
    // ======================================

    int judgedColorCount =
        judgeSystem.GetLastJudgedColorCount();

    bool hasRed = false;
    bool hasBlue = false;
    bool hasYellow = false;
    bool hasPurple = false;
    bool hasGreen = false;

    for (int i = 0; i < judgedColorCount; i++)
    {
        FrameworkColor color =
            judgeSystem.GetLastJudgedColor(i);

        switch (color)
        {
        case FrameworkColor::Red:
            hasRed = true;
            break;

        case FrameworkColor::Blue:
            hasBlue = true;
            break;

        case FrameworkColor::Yellow:
            hasYellow = true;
            break;

        case FrameworkColor::Purple:
            hasPurple = true;
            break;

        default:
            break;
        }
    }


    // ======================================
    // ブロックの設定
    // ======================================

    // 灰色ガイド
    ColorF guideGray(
        0.35f,
        0.35f,
        0.35f,
        1.0f
    );

    // 枠線の太さ
    const float guideFrame = 3.0f;

    /* ======================================
    // 灰色の足場1
    // ======================================
    {
        const float platform1X = 74.0f;
        const float platform1Y = 493.0f;
        const float platform1Width = 788.0f;
        const float platform1Height = 20.0f;

        const float platformFrame = 5.0f;

        // 足場本体
        Graphics::DrawRect(
            platform1X,
            platform1Y,
            platform1Width,
            platform1Height,
            Color::Gray
        );
    }
    */

    // ======================================
    // StageGrid管理の足場
    // ======================================
    const std::vector<StageGrid::Rect>& groundPlatforms =
        stageGrid.GetGroundPlatforms();

    for (size_t i = 0; i < groundPlatforms.size(); ++i)
    {
        const StageGrid::Rect& platform = groundPlatforms[i];
        Graphics::DrawRect(
            stageGrid.ToWorldX(platform.x) - cameraX,
            stageGrid.ToWorldY(platform.y),
            stageGrid.ToWorldSize(platform.width),
            stageGrid.ToWorldSize(platform.height),
            Color::Gray);
    }

    // CSVブロックの選択中枠
    if (currentPhase == GamePhase::Setup &&
        simulator.IsSourceFocused())
    {
        const int sourceFocusIndex = simulator.GetSourceFocusIndex();
        const float sourceStartX = 950.0f;
        const float sourceStartY = 450.0f;
        const float sourceCellSize = 22.0f;
        const float sourceCellSpacing = 5.0f;
        const float sourceBlockSize =
            sourceCellSize * 3.0f + sourceCellSpacing * 2.0f;
        const float sourceX =
            sourceStartX + (sourceFocusIndex % 3) * 4.0f *
            (sourceCellSize + sourceCellSpacing);
        const float sourceY =
            sourceStartY + (sourceFocusIndex / 3) * 4.0f *
            (sourceCellSize + sourceCellSpacing);
        const float sourceFrameWidth = 3.0f;

        Graphics::DrawRect(
            sourceX - sourceFrameWidth,
            sourceY - sourceFrameWidth,
            sourceBlockSize + sourceFrameWidth * 2.0f,
            sourceFrameWidth,
            Color::White);
        Graphics::DrawRect(
            sourceX - sourceFrameWidth,
            sourceY + sourceBlockSize,
            sourceBlockSize + sourceFrameWidth * 2.0f,
            sourceFrameWidth,
            Color::White);
        Graphics::DrawRect(
            sourceX - sourceFrameWidth,
            sourceY,
            sourceFrameWidth,
            sourceBlockSize,
            Color::White);
        Graphics::DrawRect(
            sourceX + sourceBlockSize,
            sourceY,
            sourceFrameWidth,
            sourceBlockSize,
            Color::White);
    }

    // スター1の描画
    if (!stageStarCollected)
    {
        const StageGrid::Rect starCell = stageGrid.GetStar();

        Graphics::DrawImage(
            stageGrid.ToWorldX(starCell.x) - cameraX,
            stageGrid.ToWorldY(starCell.y),
            stageGrid.ToWorldSize(starCell.width),
            stageGrid.ToWorldSize(starCell.height),
            texWhite,
            Color::Yellow);
    }

    float cellSize = PuzzleConstants::CellSize;
    float cellSpacing = PuzzleConstants::CellSpacing;
    float rightMargin = PuzzleConstants::RightMargin;

    float totalPuzzleWidth =
        GRID_WIDTH * cellSize +
        (GRID_WIDTH - 1) * cellSpacing;

    float puzzleStartX =
        PuzzleConstants::WindowWidth -
        totalPuzzleWidth -
        rightMargin;

    float puzzleStartY = PuzzleConstants::PuzzleStartY;

    ComPtr<ID3D11ShaderResourceView> baseTex =
        (texWhite.Get() != nullptr)
            ? texWhite
            : texPlayer;

    const int currentTick =
        tickManager.GetCurrentTick();

    ColorF woodColor(
        0.55f,
        0.38f,
        0.24f,
        1.0f);

    ColorF wallColor(
        0.35f,
        0.35f,
        0.35f,
        1.0f);

    auto GetCellDisplayColor = [&](const ColorF& color, int x)
    {
        ColorF displayColor = color;

        if (currentPhase == GamePhase::Playing &&
            x != currentTick - 1)
        {
            displayColor.a = 0.35f;
        }

        return displayColor;
    };

    // 盤面データを取得
    BlockCell currentGrid[GRID_WIDTH][GRID_HEIGHT];
    simulator.GetCurrentGridData(currentGrid);

    int focusedIdx = simulator.GetFocusedBlockIndex();
    int heldIdx = simulator.GetHeldIndex();
    const auto& blocks = simulator.GetBlocks();

    if (currentPhase == GamePhase::Setup)
    {
        // テック配置盤面の列番号。
        for (int x = 0; x < GRID_WIDTH; ++x)
        {
            const float drawX =
                puzzleStartX +
                x * (cellSize + cellSpacing);

            DrawDigit(
                x + 1,
                drawX + cellSize * 0.35f,
                puzzleStartY - 30.0f,
                20.0f,
                Color::White);
        }

    // 各セルを描画
    for (int x = 0; x < GRID_WIDTH; x++)
    {
        for (int y = 0; y < GRID_HEIGHT; y++)
        {
            float drawX =
                puzzleStartX +
                x * (cellSize + cellSpacing);

            float drawY =
                puzzleStartY +
                y * (cellSize + cellSpacing);

            if (simulator.IsWall(x, y))
            {
                Graphics::DrawImage(
                    drawX,
                    drawY,
                    cellSize,
                    cellSize,
                    baseTex,
                    GetCellDisplayColor(wallColor, x));
            }
            else if (currentGrid[x][y].hasBlock)
            {
                ColorF cellColor =
                    GetColorFromFramework(currentGrid[x][y].color);

                Graphics::DrawImage(
                    drawX,
                    drawY,
                    cellSize,
                    cellSize,
                    baseTex,
                    GetCellDisplayColor(cellColor, x));
            }
            else
            {
                FrameworkColor gimmickColor =
                    simulator.GetFixedGimmick(x, y);

                if (gimmickColor != FrameworkColor::None)
                {
                    ColorF gimmickBorderColor =
                        GetColorFromFramework(gimmickColor);

                    float frameWidth =
                        PuzzleConstants::FrameWidth;

                    Graphics::DrawImage(
                        drawX - frameWidth,
                        drawY - frameWidth,
                        cellSize + frameWidth * 2.0f,
                        cellSize + frameWidth * 2.0f,
                        baseTex,
                        GetCellDisplayColor(gimmickBorderColor, x));

                    Graphics::DrawImage(
                        drawX,
                        drawY,
                        cellSize,
                        cellSize,
                        baseTex,
                        GetCellDisplayColor(Color::White, x));
                }
                else
                {
                    Graphics::DrawImage(
                        drawX,
                        drawY,
                        cellSize,
                        cellSize,
                        baseTex,
                        GetCellDisplayColor(woodColor, x));
                }
            }
        }
    }

    // 配置フェーズ中の選択枠
    if (currentPhase == GamePhase::Setup)
    {
        int targetIdx =
            (heldIdx != -1)
                ? heldIdx
                : (simulator.IsSourceFocused() ? -1 : focusedIdx);

        if (targetIdx >= 0 &&
            targetIdx < static_cast<int>(blocks.size()))
        {
            const auto& block = blocks[targetIdx];

            for (int localY = 0; localY < 3; localY++)
            {
                for (int localX = 0; localX < 3; localX++)
                {
                    if (block.shape[localY][localX] == 1)
                    {
                        int gridX = block.x + localX;
                        int gridY = block.y + localY;

                        if (gridX >= 0 &&
                            gridX < GRID_WIDTH &&
                            gridY >= 0 &&
                            gridY < GRID_HEIGHT)
                        {
                            float drawX =
                                puzzleStartX +
                                gridX * (cellSize + cellSpacing);

                            float drawY =
                                puzzleStartY +
                                gridY * (cellSize + cellSpacing);

                            float frameWidth =
                                PuzzleConstants::FrameWidth;

                            ColorF frameColor =
                                (heldIdx != -1)
                                    ? Color::Orange
                                    : Color::White;

                            Graphics::DrawImage(
                                drawX - frameWidth,
                                drawY - frameWidth,
                                cellSize + frameWidth * 2.0f,
                                cellSize + frameWidth * 2.0f,
                                baseTex,
                                frameColor);

                            ColorF cellColor =
                                GetColorFromFramework(
                                    currentGrid[gridX][gridY].color);

                            Graphics::DrawImage(
                                drawX,
                                drawY,
                                cellSize,
                                cellSize,
                                baseTex,
                                cellColor);
                        }
                    }
                }

            }
        }
    }

    }

    // 各列のブロック色を描画
    if (currentPhase == GamePhase::Setup)
    {
        const float resultBarY =
            puzzleStartY +
            GRID_HEIGHT * (cellSize + cellSpacing) +
            12.0f;

        const float subBoxSize =
            cellSize / 3.0f - 2.0f;

        for (int x = 0; x < GRID_WIDTH; x++)
        {
            const float drawX =
                puzzleStartX +
                x * (cellSize + cellSpacing);

            int blockCount = 0;
            bool displayedColors[7] = {};

            for (int y = 0; y < GRID_HEIGHT; y++)
            {
                if (currentGrid[x][y].hasBlock)
                {
                    FrameworkColor frameworkColor =
                        currentGrid[x][y].color;
                    int colorIndex =
                        static_cast<int>(frameworkColor);

                    if (colorIndex >= 0 &&
                        colorIndex < 7 &&
                        displayedColors[colorIndex])
                    {
                        continue;
                    }

                    if (colorIndex >= 0 && colorIndex < 7)
                    {
                        displayedColors[colorIndex] = true;
                    }

                    ColorF blockColor =
                        GetColorFromFramework(frameworkColor);

                    float subY =
                        resultBarY +
                        blockCount * (subBoxSize + 2.0f);

                    Graphics::DrawImage(
                        drawX,
                        subY,
                        cellSize,
                        subBoxSize,
                        baseTex,
                        blockColor);

                    blockCount++;
                }
            }

            if (blockCount == 0)
            {
                Graphics::DrawImage(
                    drawX,
                    resultBarY,
                    cellSize,
                    18.0f,
                    baseTex,
                    Color::Gray);
            }
        }
    }
    else
    {
        // 変更後：左右に余白を残して画面幅いっぱいに伸ばす
        const float resultBarMargin = 160.0f;   // 左右の余白
        const float resultBarWidth =
            PuzzleConstants::WindowWidth - resultBarMargin * 2.0f;
        const float resultBarHeight = 8.0f;
        const float resultBarX = resultBarMargin;
        const float resultBarY = 10.0f;

        const float resultBoxY = resultBarY + resultBarHeight + 6.0f;
        const float subBoxSize =
            cellSize / 3.0f - 2.0f;
        const float resultBoxHeight =
            (subBoxSize + 2.0f) * 3.0f;
        const float resultBoxWidth =
            (resultBarWidth -
             (GRID_WIDTH - 1) * 6.0f) / GRID_WIDTH;
        const float resultBoxSpacing = 6.0f;
        const float resultBoxStartX =
            resultBarX;

        Graphics::DrawRect(
            resultBarX,
            resultBarY,
            resultBarWidth,
            resultBarHeight,
            Color::White);

        for (int x = 0; x < GRID_WIDTH; ++x)
        {
            const float drawX =
                resultBoxStartX +
                x * (resultBoxWidth + resultBoxSpacing);

            ColorF segmentColors[3] = {
                ColorF(0.35f, 0.35f, 0.35f, 1.0f),
                ColorF(0.35f, 0.35f, 0.35f, 1.0f),
                ColorF(0.35f, 0.35f, 0.35f, 1.0f)
            };
            int segmentColorCount = 0;
            bool displayedColors[7] = {};

            for (int y = 0; y < GRID_HEIGHT; ++y)
            {
                if (currentGrid[x][y].hasBlock)
                {
                    const FrameworkColor frameworkColor =
                        currentGrid[x][y].color;
                    const int colorIndex =
                        static_cast<int>(frameworkColor);

                    if (colorIndex >= 0 &&
                        colorIndex < 7 &&
                        displayedColors[colorIndex])
                    {
                        continue;
                    }

                    if (colorIndex >= 0 && colorIndex < 7)
                    {
                        displayedColors[colorIndex] = true;
                    }

                    if (segmentColorCount < 3)
                    {
                        segmentColors[segmentColorCount] =
                            GetColorFromFramework(frameworkColor);
                        segmentColorCount++;
                    }
                }
            }

            for (int colorIndex = 0;
                colorIndex < segmentColorCount;
                ++colorIndex)
            {
                Graphics::DrawImage(
                    drawX,
                    resultBoxY +
                    colorIndex * (subBoxSize + 2.0f),
                    resultBoxWidth,
                    subBoxSize,
                    baseTex,
                    GetCellDisplayColor(segmentColors[colorIndex], x));   
            }

            if (segmentColorCount == 0)
            {
                Graphics::DrawImage(
                    drawX,
                    resultBoxY,
                    resultBoxWidth,
                    18.0f,
                    baseTex,
                    GetCellDisplayColor(Color::Gray, x));   
            }
        }

        const float progress = tickManager.GetProgress();
        const float progressPosition =
            (currentTick - 1 + progress) / GRID_WIDTH;
        const float progressX =
            resultBarX + resultBarWidth * progressPosition;

        Graphics::DrawRect(
            resultBarX,
            resultBarY,
            progressX - resultBarX,
            resultBarHeight,
            Color::Black);
    }

    // コンソールへの配置状態表示(デバック用)
    if (currentPhase == GamePhase::Setup &&
        needsRedraw)
    {
        system("cls");

        cout << "=== 【フェーズ: パズル配置】 ===\n";
        simulator.DrawGrid();

        if (heldIdx != -1)
        {
            cout << "\n状態: 【ブロック移動中】 "
                    "(スペースキーで配置)\n";
        }
        else
        {
            cout << "\n状態: 【ブロック選択中】 "
                    "(W/A/S/Dで選択, スペースで掴む)\n";
        }

        cout << "操作: [W/A/S/D]移動 "
                "[Space]決定/解除 "
                "[R]リセット "
                "[Enter]プレイ開始\n";

        needsRedraw = false;
    }

    if (resultShown)
    {
        DrawResultOverlay();
    }

    // 色付きオブジェクトはステージグリッドの配置情報から描画する。
    const std::vector<StageGrid::ColoredObject>& coloredObjects =
        stageGrid.GetColoredObjects();

    for (size_t i = 0; i < coloredObjects.size(); ++i)
    {
        const StageGrid::Rect& object = coloredObjects[i].bounds;

        ColorF borderColor = Color::White;
        ColorF inactiveColor = guideGray;
        bool isActive = false;

        if (i == 0)
        {
            borderColor = Color::Yellow;
            isActive = hasYellow;
        }
        else if (i == 1 || i == 2)
        {
            borderColor = Color::Red;
            isActive = hasRed;
        }
        else if (i == 3)
        {
            borderColor = Color::Blue;
            isActive = hasBlue;
        }
        else if (i == 4)
        {
            borderColor = Color::Purple;
            isActive = hasPurple;
        }

        const float x = stageGrid.ToWorldX(object.x);
        const float y = stageGrid.ToWorldY(object.y);
        const float width = stageGrid.ToWorldSize(object.width);
        const float height = stageGrid.ToWorldSize(object.height);

        Graphics::DrawRect(
            x - cameraX,
            y,
            width,
            height,
            borderColor);

        Graphics::DrawRect(
            x + guideFrame - cameraX,
            y + guideFrame,
            width - guideFrame * 2.0f,
            height - guideFrame * 2.0f,
            isActive ? borderColor : inactiveColor);
    }
}

void GameScene::DrawResultOverlay()
{
    const int collectedCount =
        (stageStarCollected ? 1 : 0) +
        (clearStarCollected ? 1 : 0) +
        (tickStarCollected ? 1 : 0);

    const float panelX = 300.0f;
    const float panelY = 120.0f;
    const float panelWidth = 680.0f;
    const float panelHeight = 440.0f;

    // 背景パネル
    Graphics::DrawRect(
        panelX,
        panelY,
        panelWidth,
        panelHeight,
        ColorF(0.08f, 0.08f, 0.12f, 0.95f));

    // パネルの枠
    const float border = 8.0f;

    Graphics::DrawRect(
        panelX,
        panelY,
        panelWidth,
        border,
        Color::Yellow);

    Graphics::DrawRect(
        panelX,
        panelY + panelHeight - border,
        panelWidth,
        border,
        Color::Yellow);

    Graphics::DrawRect(
        panelX,
        panelY,
        border,
        panelHeight,
        Color::Yellow);

    Graphics::DrawRect(
        panelX + panelWidth - border,
        panelY,
        border,
        panelHeight,
        Color::Yellow);

    // タイトルバー
    Graphics::DrawRect(
        panelX + 150.0f,
        panelY + 45.0f,
        380.0f,
        18.0f,
        Color::White);

    // 3種類のスターを表示
    const float starSize = 64.0f;
    const float starY = panelY + 145.0f;
    const float firstStarX = panelX + 125.0f;

    const bool stars[3] = {
        stageStarCollected,
        clearStarCollected,
        tickStarCollected
    };

    for (int i = 0; i < 3; i++)
    {
        const ColorF starColor =
            stars[i]
                ? Color::Yellow
                : ColorF(
                    0.25f,
                    0.25f,
                    0.25f,
                    1.0f);

        Graphics::DrawImage(
            firstStarX + i * 150.0f,
            starY,
            starSize,
            starSize,
            texWhite,
            starColor);
    }

    // 獲得数 / 3
    DrawDigit(
        collectedCount,
        panelX + 245.0f,
        panelY + 285.0f,
        52.0f,
        Color::Yellow);

    Graphics::DrawRect(
        panelX + 345.0f,
        panelY + 310.0f,
        40.0f,
        7.0f,
        Color::White);

    DrawDigit(
        3,
        panelX + 425.0f,
        panelY + 285.0f,
        52.0f,
        Color::White);

    // スペースキー待機表示
    Graphics::DrawRect(
        panelX + 120.0f,
        panelY + 385.0f,
        440.0f,
        18.0f,
        Color::Green);
}