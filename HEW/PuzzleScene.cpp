#include "PuzzleScene.h"
#include "ActionScene.h"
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

    texPlayer = Graphics::LoadTexture(L"assets\\ui.png");
    texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");

    player.Init(texPlayer);

    const StageGrid::Rect playerCell = m_session->stageGrid.GetPlayer();
    player.SetPos(
        m_session->stageGrid.ToWorldX(playerCell.x),
        m_session->stageGrid.ToWorldY(playerCell.y));
    player.SetVelocityY(0.0f);
    player.SetGrounded(true);
    player.SetDead(false);

    bo.Init(texWhite);
    SyncSourceBlocks();

    isSpacePressedLastFrame = false;
    needsRedraw = true;
}

void PuzzleScene::Update()
{
    PlacementSimulator& simulator = m_session->simulator;

    player.UpdateGravity(
        PuzzleConstants::WindowWidth,
        720.0f);

    bool puzzleUpdated = simulator.UpdateInput();

    const bool isSpaceCurrent = Input::IsKeyHeld(Key::Space);

    if (isSpaceCurrent && !isSpacePressedLastFrame)
    {
        simulator.ToggleGrab();
        puzzleUpdated = true;
    }

    isSpacePressedLastFrame = isSpaceCurrent;

    if (Input::IsKeyPressed(Key::C))
    {
        // Cキー：選択中のブロックをブロック置き場に戻す
        puzzleUpdated =
            simulator.ReturnHeldBlockToSource() || puzzleUpdated;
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

void PuzzleScene::Draw()
{
    StageSession& session = *m_session;
    PlacementSimulator& simulator = session.simulator;

    StageDraw::DrawStarCount(session.CollectedStarCount());

    // ステージ（等倍）。パズル画面では色付きオブジェクトは光らせない。
    const StageDraw::StageView view{};
    const StageDraw::ActiveColors noActiveColors{};

    StageDraw::DrawStage(
        session.stageGrid,
        texWhite,
        session.stageStarCollected,
        view,
        noActiveColors);

    player.Draw(0.0f);

    // 右下のブロック置き場
    bo.Draw();

    // ======================================
    // ブロック置き場の選択中枠
    // ======================================
    if (simulator.IsSourceFocused())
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

    // ======================================
    // パズル盤面
    // ======================================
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
                    // 固定ギミック：色枠＋白いマス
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

    // 選択中・移動中のブロックの枠
    {
        const int targetIdx =
            (heldIdx != -1)
            ? heldIdx
            : (simulator.IsSourceFocused() ? -1 : focusedIdx);

        if (targetIdx >= 0 &&
            targetIdx < static_cast<int>(blocks.size()))
        {
            const PlacedBlock& block = blocks[targetIdx];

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
                        puzzleStartX +
                        gridX * (cellSize + cellSpacing);

                    const float drawY =
                        puzzleStartY +
                        gridY * (cellSize + cellSpacing);

                    const ColorF frameColor =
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

                    Graphics::DrawImage(
                        drawX, drawY, cellSize, cellSize,
                        baseTex,
                        GetColorFromFramework(
                            currentGrid[gridX][gridY].color));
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

    // ======================================
    // コンソールへの配置状態表示（デバッグ用）
    // ======================================
    if (needsRedraw)
    {
        system("cls");

        std::cout << "=== 【フェーズ: パズル配置】 ===\n";
        simulator.DrawGrid();

        if (heldIdx != -1)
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
            "[E]アクション画面へ\n";

        needsRedraw = false;
    }
}