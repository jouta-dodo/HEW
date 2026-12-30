#include "PuzzleScene.h"
#include "ActionScene.h"
#include "StageSelectScene.h"
#include "StageDraw.h"
#include "PuzzleConstants.h"
#include "Input.h"

#include <cstdlib>
#include <iostream>
#include <utility>

PuzzleScene::PuzzleScene(std::shared_ptr<StageSession> session)
    : m_session(std::move(session))
{
}

void PuzzleScene::SyncSourceBlocks()
{
    for (int sourceIndex = 0; sourceIndex < 6; sourceIndex++)
    {
        bo.SetSourceBlockVisible(
            sourceIndex,
            m_session->simulator.IsSourceBlockAvailable(sourceIndex));
    }
}

void PuzzleScene::Init()
{
    std::cout << " パズル画面初期化 \n";

    texPlayer = Graphics::LoadTexture(L"assets\\tama.png");
    texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");
    texSelect = Graphics::LoadTexture(L"assets\\siroiro.png");
    texAction = Graphics::LoadTexture(L"assets\\siroiro.png");
    texReset = Graphics::LoadTexture(L"assets\\siroiro.png");

    texPaints = Graphics::LoadTexture(L"assets\\Paints-Sheet.png");

    player.Init(texPlayer);

    const StageGrid::Rect playerCell = m_session->stageGrid.GetPlayer();
    player.SetPos(
        m_session->stageGrid.ToWorldX(playerCell.x),
        m_session->stageGrid.ToWorldY(playerCell.y));
    player.SetVelocityY(0.0f);
    player.SetGrounded(true);
    player.SetDead(false);

    // ステージの ブロック.csv（StageSession が読み込み済み）を右下の一覧に表示する
    bo.Init(texWhite, m_session->blockData);
    SyncSourceBlocks();

    isSpacePressedLastFrame = false;
    isTabPressedLastFrame = false;
    isBottomButtonFocused = false;
    selectedButtonIndex = static_cast<int>(BottomButton::ActionScene);
    needsRedraw = true;
}

void PuzzleScene::Update()
{
    StageSession& session = *m_session;
    PlacementSimulator& simulator = session.simulator;

    // 【デバッグ用】Shift+C：ステージセレクトへすぐ戻る
    // （C だけの時は、下の「ブロックを置き場に戻す」が動く）
    if (Input::IsKeyHeld(Key::Shift) && Input::IsKeyPressed(Key::C))
    {
        SceneManager::ChangeScene(new StageSelectScene());
        return;
    }

    player.UpdateGravity(
        PuzzleConstants::WindowWidth,
        720.0f);

    const bool isSpaceCurrent = Input::IsKeyHeld(Key::Space);
    const bool spaceTriggered = isSpaceCurrent && !isSpacePressedLastFrame;
    isSpacePressedLastFrame = isSpaceCurrent;

    const bool isTabCurrent = (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
    const bool tabTriggered = isTabCurrent && !isTabPressedLastFrame;
    isTabPressedLastFrame = isTabCurrent;

    // Tabキー：パズル操作と下部3ボタン選択の切替
    if (tabTriggered)
    {
        isBottomButtonFocused = !isBottomButtonFocused;
        needsRedraw = true;
    }

    bool puzzleUpdated = false;

    if (isBottomButtonFocused)
    {
        // A/Dで3ボタンを選択移動
        if (Input::IsKeyPressed(Key::A) || Input::IsKeyPressed(Key::Left))
        {
            selectedButtonIndex =
                (selectedButtonIndex + static_cast<int>(BottomButton::Count) - 1) %
                static_cast<int>(BottomButton::Count);
        }

        if (Input::IsKeyPressed(Key::D) || Input::IsKeyPressed(Key::Right))
        {
            selectedButtonIndex =
                (selectedButtonIndex + 1) %
                static_cast<int>(BottomButton::Count);
        }

        // Space または Enter で選択中のボタンを実行
        if (spaceTriggered || Input::IsKeyPressed(Key::Enter))
        {
            const BottomButton chosen =
                static_cast<BottomButton>(selectedButtonIndex);

            if (chosen == BottomButton::StageSelect)
            {
                SceneManager::ChangeScene(new StageSelectScene());
                return;
            }
            else if (chosen == BottomButton::ActionScene)
            {
                SceneManager::ChangeScene(new ActionScene(m_session));
                return;
            }
            else if (chosen == BottomButton::ResetPuzzle)
            {
                simulator.ResetBlocks();
                SyncSourceBlocks();
                isBottomButtonFocused = false;
                puzzleUpdated = true;
            }
        }
    }
    else
    {
        puzzleUpdated = simulator.UpdateInput();

        if (spaceTriggered)
        {
            simulator.ToggleGrab();
            puzzleUpdated = true;
        }

        if (Input::IsKeyPressed(Key::C))
        {
            // Cキー：選択中のブロックをブロック置き場に戻す
            puzzleUpdated =
                simulator.ReturnHeldBlockToSource() || puzzleUpdated;
        }
    }

    // Rキー：パズルのリセット
    if ((GetAsyncKeyState('R') & 0x8000))
    {
        simulator.ResetBlocks();
        puzzleUpdated = true;
    }

    SyncSourceBlocks();

    // Eキー：アクション画面へ
    if (Input::IsKeyPressed(Key::E))
    {
        SceneManager::ChangeScene(new ActionScene(m_session));
        return;
    }

    if (puzzleUpdated)
    {
        needsRedraw = true;
    }
}

void PuzzleScene::DrawStagePreview(const StageSession& session)
{
    // プレビュー枠（左上）。ステージは16:9なので、枠も16:9にすると隙間なく収まる
    const float previewX = 56.0f;
    const float previewY = 104.0f;
    const float previewW = 640.0f;
    const float previewH = 360.0f;

    const ComPtr<ID3D11ShaderResourceView> previewTex =
        (texWhite.Get() != nullptr) ? texWhite : texPlayer;

    // プレビュー背景枠（白）
    Graphics::DrawImage(
        previewX,
        previewY,
        previewW,
        previewH,
        previewTex,
        Color::White);

    // ステージの実際の幅を求める（ActionSceneと同じ。壁の右端）
    const StageGrid& grid = session.stageGrid;
    const std::vector<StageGrid::Rect>& walls = grid.GetWalls();

    float stageW = 0.0f;

    for (size_t i = 0; i < walls.size(); ++i)
    {
        const float wallRight =
            grid.ToWorldX(walls[i].x) +
            grid.ToWorldSize(walls[i].width);

        if (wallRight > stageW)
        {
            stageW = wallRight;
        }
    }

    if (walls.empty())
    {
        stageW = PuzzleConstants::WorldWidth;
    }

    // 画面より狭いステージは、画面幅にそろえる（アクション画面の見え方と同じ）
    if (stageW < PuzzleConstants::WindowWidth)
    {
        stageW = PuzzleConstants::WindowWidth;
    }

    const float stageH = 720.0f;

    // 枠にぴったり収まる倍率
    const float scaleX = previewW / stageW;
    const float scaleY = previewH / stageH;
    const float previewScale = (scaleX < scaleY) ? scaleX : scaleY;

    // 枠の中央に配置する
    StageDraw::StageView previewView;
    previewView.offsetX =
        previewX + (previewW - stageW * previewScale) * 0.5f;
    previewView.offsetY =
        previewY + (previewH - stageH * previewScale) * 0.5f;
    previewView.scale = previewScale;
    previewView.worldWidth = stageW;

    previewView.texPaints = texPaints;
    previewView.world = StageDraw::WorldOfStage(session.stageIndex);

    const StageDraw::ActiveColors noActiveColors{};
    StageDraw::DrawStage(
        session.stageGrid,
        previewTex,
        session.stageStarCollected,
        previewView,
        noActiveColors);
}

void PuzzleScene::DrawBottomButtons()
{
    const float buttonY = 612.0f;
    const float buttonH = 56.0f;
    const float buttonW = 220.0f;
    const float spacing = 28.0f;
    const float startX = 56.0f;

    const ComPtr<ID3D11ShaderResourceView> textures[3] = {
        texSelect,
        texAction,
        texReset
    };

    const ColorF colors[3] = {
        Color::Green,
        Color::Blue,
        Color::Magenta
    };

    for (int i = 0; i < 3; ++i)
    {
        const float x = startX + i * (buttonW + spacing);

        if (isBottomButtonFocused && i == selectedButtonIndex)
        {
            Graphics::DrawRect(
                x - 5.0f,
                buttonY - 5.0f,
                buttonW + 10.0f,
                buttonH + 10.0f,
                Color::Cyan);
        }

        Graphics::DrawImage(
            x,
            buttonY,
            buttonW,
            buttonH,
            textures[i],
            colors[i]);
    }
}

void PuzzleScene::Draw()
{
    StageSession& session = *m_session;
    PlacementSimulator& simulator = session.simulator;

    // 背景とスター数表示
    Graphics::DrawRect(
        0.0f,
        0.0f,
        static_cast<float>(PuzzleConstants::WindowWidth),
        720.0f,
        ColorF(0.75f, 0.78f, 0.80f, 1.0f));

    // 左上：絵具3つ（スター1・2・3）。世界の色。17px×3倍=51px
    StageDraw::DrawPaintRow(
        texPaints,
        StageDraw::WorldOfStage(session.stageIndex),
        session.stageStarCollected,
        session.clearStarCollected,
        session.tickStarCollected,
        56.0f, 32.0f, 51.0f, 10.0f);

    // 左上：アクション画面のマッププレビュー
    DrawStagePreview(session);

    // 右下のブロック置き場
    bo.Draw();

    // ブロック置き場の選択中枠
    if (!isBottomButtonFocused && simulator.IsSourceFocused())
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

    // パズル盤面（右上）
    const float cellSize = PuzzleConstants::CellSize;
    const float cellSpacing = PuzzleConstants::CellSpacing;
    const float rightMargin = PuzzleConstants::RightMargin;
    const float frameWidth = PuzzleConstants::FrameWidth;

    const float totalPuzzleWidth =
        GRID_WIDTH * cellSize +
        (GRID_WIDTH - 1) * cellSpacing;

    const float puzzleStartX =
        PuzzleConstants::WindowWidth -
        totalPuzzleWidth -
        rightMargin;

    const float puzzleStartY = PuzzleConstants::PuzzleStartY;

    const ComPtr<ID3D11ShaderResourceView> baseTex =
        (texWhite.Get() != nullptr)
        ? texWhite
        : texPlayer;

    const ColorF woodColor(0.55f, 0.38f, 0.24f, 1.0f);
    const ColorF wallColor(0.35f, 0.35f, 0.35f, 1.0f);

    BlockCell currentGrid[GRID_WIDTH][GRID_HEIGHT];
    simulator.GetCurrentGridData(currentGrid);

    const int focusedIdx = simulator.GetFocusedBlockIndex();
    const int heldIdx = simulator.GetHeldIndex();
    const std::vector<PlacedBlock>& blocks = simulator.GetBlocks();

    // 列番号
    for (int x = 0; x < GRID_WIDTH; ++x)
    {
        const float drawX =
            puzzleStartX +
            x * (cellSize + cellSpacing);

        StageDraw::DrawDigit(
            x + 1,
            drawX + cellSize * 0.35f,
            puzzleStartY - 30.0f,
            20.0f,
            Color::White);
    }

    // 各セル
    for (int x = 0; x < GRID_WIDTH; x++)
    {
        for (int y = 0; y < GRID_HEIGHT; y++)
        {
            const float drawX =
                puzzleStartX +
                x * (cellSize + cellSpacing);

            const float drawY =
                puzzleStartY +
                y * (cellSize + cellSpacing);

            if (simulator.IsWall(x, y))
            {
                Graphics::DrawImage(
                    drawX, drawY, cellSize, cellSize,
                    baseTex, wallColor);
            }
            else if (currentGrid[x][y].hasBlock)
            {
                Graphics::DrawImage(
                    drawX, drawY, cellSize, cellSize,
                    baseTex,
                    GetColorFromFramework(currentGrid[x][y].color));
            }
            else
            {
                const FrameworkColor gimmickColor =
                    simulator.GetFixedGimmick(x, y);

                if (gimmickColor != FrameworkColor::None)
                {
                    Graphics::DrawImage(
                        drawX - frameWidth,
                        drawY - frameWidth,
                        cellSize + frameWidth * 2.0f,
                        cellSize + frameWidth * 2.0f,
                        baseTex,
                        GetColorFromFramework(gimmickColor));

                    Graphics::DrawImage(
                        drawX, drawY, cellSize, cellSize,
                        baseTex, Color::White);
                }
                else
                {
                    Graphics::DrawImage(
                        drawX, drawY, cellSize, cellSize,
                        baseTex, woodColor);
                }
            }
        }
    }

    // 置いたブロックの外枠（形の境目に白い線を引く）
    for (size_t i = 0; i < blocks.size(); i++)
    {
        const PlacedBlock& placed = blocks[i];

        // 掴んでいるブロックは、下の選択枠で描くので除く
        if (!placed.isPlaced)
        {
            continue;
        }

        const float halfFrame = frameWidth * 0.5f;
        const float frameSize = cellSize + frameWidth;

        for (int localY = 0; localY < 3; localY++)
        {
            for (int localX = 0; localX < 3; localX++)
            {
                const int gridX = placed.x + localX;
                const int gridY = placed.y + localY;

                if (gridX < 0 || gridX >= GRID_WIDTH ||
                    gridY < 0 || gridY >= GRID_HEIGHT)
                {
                    continue;
                }

                const float drawX =
                    puzzleStartX + gridX * (cellSize + cellSpacing);
                const float drawY =
                    puzzleStartY + gridY * (cellSize + cellSpacing);

                const float leftX = drawX - halfFrame;
                const float rightX = drawX + cellSize - halfFrame;
                const float topY = drawY - halfFrame;
                const float bottomY = drawY + cellSize - halfFrame;

                const int here = placed.shape[localY][localX];

                // 右との境目
                if (localX < 2 && here != placed.shape[localY][localX + 1])
                {
                    Graphics::DrawRect(rightX, topY, frameWidth, frameSize, Color::White);
                }
                // 下との境目
                if (localY < 2 && here != placed.shape[localY + 1][localX])
                {
                    Graphics::DrawRect(leftX, bottomY, frameSize, frameWidth, Color::White);
                }
                // 3x3の外側に接する辺
                if (here == 1)
                {
                    if (localX == 0)
                    {
                        Graphics::DrawRect(leftX, topY, frameWidth, frameSize, Color::White);
                    }
                    if (localX == 2)
                    {
                        Graphics::DrawRect(rightX, topY, frameWidth, frameSize, Color::White);
                    }
                    if (localY == 0)
                    {
                        Graphics::DrawRect(leftX, topY, frameSize, frameWidth, Color::White);
                    }
                    if (localY == 2)
                    {
                        Graphics::DrawRect(leftX, bottomY, frameSize, frameWidth, Color::White);
                    }
                }
            }
        }
    }

    // 選択中・移動中のブロックの枠
    if (!isBottomButtonFocused)
    {
        const int targetIdx =
            (heldIdx != -1)
            ? heldIdx
            : (simulator.IsSourceFocused() ? -1 : focusedIdx);

        if (targetIdx >= 0 &&
            targetIdx < static_cast<int>(blocks.size()))
        {
            const PlacedBlock& block = blocks[targetIdx];

            // 1周目：全マスの枠、2周目：全マスの中身（内側に線が出ないようにする）
            for (int pass = 0; pass < 2; pass++)
            {
                for (int localY = 0; localY < 3; localY++)
                {
                    for (int localX = 0; localX < 3; localX++)
                    {
                        if (block.shape[localY][localX] != 1)
                        {
                            continue;
                        }

                        const int gridX = block.x + localX;
                        const int gridY = block.y + localY;

                        if (gridX < 0 || gridX >= GRID_WIDTH ||
                            gridY < 0 || gridY >= GRID_HEIGHT)
                        {
                            continue;
                        }

                        const float drawX =
                            puzzleStartX + gridX * (cellSize + cellSpacing);
                        const float drawY =
                            puzzleStartY + gridY * (cellSize + cellSpacing);

                        if (pass == 0)
                        {
                            // 掴み中はオレンジ、選択中は黒（白い外枠と区別するため）
                            const ColorF frameColor =
                                (heldIdx != -1) ? Color::Orange : Color::Black;

                            Graphics::DrawImage(
                                drawX - frameWidth,
                                drawY - frameWidth,
                                cellSize + frameWidth * 2.0f,
                                cellSize + frameWidth * 2.0f,
                                baseTex,
                                frameColor);
                        }
                        else
                        {
                            Graphics::DrawImage(
                                drawX, drawY, cellSize, cellSize,
                                baseTex,
                                GetColorFromFramework(
                                    currentGrid[gridX][gridY].color));
                        }
                    }
                }
            }
        }
    }

    // 盤面の下：各列のブロック色（全列を濃く表示）
    const float resultBarY =
        puzzleStartY +
        GRID_HEIGHT * (cellSize + cellSpacing) +
        12.0f;

    StageDraw::DrawColumnColors(
        currentGrid,
        baseTex,
        puzzleStartX,
        resultBarY,
        cellSize,
        cellSpacing,
        -1);

    // 下部3ボタン
    DrawBottomButtons();

    // コンソールへの配置状態表示（デバッグ用）
    if (needsRedraw)
    {
        system("cls");

        std::cout << "=== 【フェーズ: パズル配置】 ===\n";
        simulator.DrawGrid();

        if (isBottomButtonFocused)
        {
            std::cout << "\n状態: 【下部ボタン選択中】 "
                "(A/Dで選択, Space/Enterで決定, Tabで戻る)\n";
        }
        else if (heldIdx != -1)
        {
            std::cout << "\n状態: 【ブロック移動中】 "
                "(スペースキーで配置)\n";
        }
        else
        {
            std::cout << "\n状態: 【ブロック選択中】 "
                "(W/A/S/Dで選択, スペースで掴む)\n";
        }

        std::cout << "操作: [W/A/S/D]移動 "
            "[Space]決定/解除 "
            "[C]置き場に戻す "
            "[R]リセット "
            "[Tab]ボタン切替 "
            "[E]アクション画面へ\n";

        needsRedraw = false;
    }
}