#include "PuzzleScene.h"
#include "ActionScene.h"
#include "StageSelectScene.h"
#include "StageDraw.h"
#include "PuzzleConstants.h"
#include "Input.h"
#include "Audio.h"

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
    //texBlock = Graphics::LoadTexture(L"assets\\block.png");
    texSelect = Graphics::LoadTexture(L"assets\\siroiro.png");
    texAction = Graphics::LoadTexture(L"assets\\siroiro.png");
    texReset = Graphics::LoadTexture(L"assets\\siroiro.png");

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
    isTabPressedLastFrame = false;
    isBottomButtonFocused = false;
    selectedButtonIndex = static_cast<int>(BottomButton::ActionScene);
    needsRedraw = true;
}

void PuzzleScene::Update()
{
    StageSession& session = *m_session;
    PlacementSimulator& simulator = session.simulator;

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

    bool oldisBottomButtonFocused = isBottomButtonFocused;    

    if (simulator.GetSelectPhase() == PlacementSimulator::SelectPhase::buttonSelect)
    {
        isBottomButtonFocused = true;
    }
    else
    {
        isBottomButtonFocused = false;
    }

    if (oldisBottomButtonFocused != isBottomButtonFocused)
    {
        needsRedraw = true;
    }

    bool puzzleUpdated = false;

    if (isBottomButtonFocused)
    {
        // A/Dで3ボタンを選択移動
        if (Input::IsKeyPressed(Key::A) || Input::IsKeyPressed(Key::Left))
        {
            //Audio::PlaySE(L"SE_Select");
            selectedButtonIndex =
                (selectedButtonIndex + static_cast<int>(BottomButton::Count) - 1) %
                static_cast<int>(BottomButton::Count);
        }

        if (Input::IsKeyPressed(Key::D) || Input::IsKeyPressed(Key::Right))
        {
            //Audio::PlaySE(L"SE_Select");
            //ボタン選択の右側で右を入力したらブロックの選択画面に行く
            if (selectedButtonIndex == 2)
            {
                simulator.SetSelectPhase();
                isBottomButtonFocused = false;
                selectedButtonIndex = 1;
            }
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
    // プレビュー枠（左上）
    const float previewX = 100.0f;
    const float previewY = 80.0f;
    const float previewW = 560.0f;
    const float previewH = 315.0f;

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

    // 地面の長さが白枠（previewW）内に収まるよう倍率を計算
    const float baseWorldW = static_cast<float>(PuzzleConstants::WorldWidth);
    const float baseWorldH = 720.0f;

    // ワールド横幅が画面幅（1280）より大きい場合も枠内に収める
    const float denomW = (baseWorldW > static_cast<float>(PuzzleConstants::WindowWidth))
        ? baseWorldW
        : static_cast<float>(PuzzleConstants::WindowWidth);

    const float scaleX = 7.0f / 16.0f;
    //const float scaleX = (denomW > 0.0f) ? (previewW / denomW) : 0.25f;
    const float scaleY = 7.0f / 16.0f;
    //const float scaleY = (baseWorldH > 0.0f) ? (previewH / baseWorldH) : 0.25f;
    const float previewScale = (scaleX < scaleY) ? scaleX : scaleY;

    // 地面が枠の下側（枠高さの約85%位置）に来るように縦オフセットを調整
    const float scaledH = baseWorldH * previewScale;
    const float groundTargetOffset = (previewH - scaledH) * 0.85f;

    StageDraw::StageView previewView;
    previewView.offsetX = previewX;
    previewView.offsetY = previewY + groundTargetOffset;
    previewView.scale = previewScale;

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
    const float startX  = 100.0f;
    const float buttonY = 612.0f;
    const float buttonW = 170.0f;   //上のプレビュー画面の幅とそろえる
    const float buttonH = 56.0f;
    const float spacing = 25.0f;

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

    StageDraw::DrawStarCount(session.CollectedStarCount());

    // 左上：アクション画面のマッププレビュー
    DrawStagePreview(session);

    //右下の画面の後ろの白背景
    Graphics::DrawImage(DrawstartX - 20.0f, DrawstartY - 20.0f,
        PuzzleConstants::TotalPuzzleWidth + 40.0f, TotalLowerHeight + 40.0f, texWhite);

    // 右下のブロック置き場
    bo.Draw();

    // ブロック置き場の選択中枠
    if (!isBottomButtonFocused && simulator.IsSourceFocused())
    {
        const int sourceFocusIndex = simulator.GetSourceFocusIndex();
        const float sourceStartX = DrawstartX;
        const float sourceStartY = DrawstartY;
        const float sourceCellSize = lowerBlockSize;
        const float sourceCellSpacing = lowerSpace;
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
            Color::Black);
        Graphics::DrawRect(
            sourceX - sourceFrameWidth,
            sourceY + sourceBlockSize,
            sourceBlockSize + sourceFrameWidth * 2.0f,
            sourceFrameWidth,
            Color::Black);
        Graphics::DrawRect(
            sourceX - sourceFrameWidth,
            sourceY,
            sourceFrameWidth,
            sourceBlockSize,
            Color::Black);
        Graphics::DrawRect(
            sourceX + sourceBlockSize,
            sourceY,
            sourceFrameWidth,
            sourceBlockSize,
            Color::Black);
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

    //右上の画面の後ろの白背景
    Graphics::DrawImage(puzzleStartX - 20.0f, 20.0f,
        PuzzleConstants::TotalPuzzleWidth + 40.0f, PuzzleConstants::TotalPuzzleHeight + 140.0f, texWhite);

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
            Color::Black);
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

    /*
    for (int x = 0;x < GRID_WIDTH;x++)
    {
        for (int y = 0;y < GRID_HEIGHT;y++)
        {

            if (comparisonX > GRID_WIDTH || comparisonY > GRID_HEIGHT)
            {
                break;
            }   
            const float drawX =
                puzzleStartX +
                x * (cellSize + cellSpacing);

            const float drawY =
                puzzleStartY +
                y * (cellSize + cellSpacing);

            const float frameX = drawX + cellSize * (x + 1);
            const float frameY = drawY + cellSize * (y + 1);



            if (currentGrid[x][y].color != currentGrid[comparisonX][y].color)
            {
                Graphics::DrawRect(frameX, drawY, frameWidth, cellSize, Color::White);
            }
            
            if (currentGrid[x][y].color != currentGrid[x][comparisonY].color)
            {
                Graphics::DrawRect(drawX, frameY, cellSize, frameWidth, Color::White);
            }
        }
    }
    */
    if (blocks.size() > 0)
    {
        for (int i = 0;i < static_cast<int>(blocks.size());i++)
        {
            int blockID = blocks[i].id;
            if (!blocks[i].isPlaced)
            {
                continue;
            }

            const PlacedBlock& block = blocks[i];

            for (int localY = 0; localY < 3; localY++)
            {
                for (int localX = 0; localX < 3; localX++)
                {
                    //比較用のx,y
                    int comparisonX = localX + 1;
                    int comparisonY = localY + 1;

                    if (comparisonX > 3)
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

                    const float frameX = drawX + cellSize - frameWidth / 2;
                    const float frameY = drawY + cellSize - frameWidth / 2;

                    //枠線の縦の描画
                    if (localX < 2)
                    {
                        if (block.shape[localY][localX] != block.shape[localY][comparisonX])
                        {
                            Graphics::DrawRect(frameX, drawY, frameWidth, cellSize, Color::White);
                        }
                    }
                    //範囲外の左側
                    if (localX == 0 && block.shape[localY][localX] == 1)
                    {
                        Graphics::DrawRect(drawX, drawY, frameWidth, cellSize, Color::White);
                    }
                    //範囲外の右側
                    if (localX == 2 && block.shape[localY][localX] == 1)
                    {
                        Graphics::DrawRect(frameX, drawY, frameWidth, cellSize, Color::White);
                    }

                    //枠線の横の描画
                    if (localY < 2)
                    {
                        if (block.shape[localY][localX] != block.shape[comparisonY][localX])
                        {
                            Graphics::DrawRect(drawX, frameY, cellSize, frameWidth, Color::White);
                        }
                    }
                    //範囲外の上側
                    if (localY == 0 && block.shape[localY][localX] == 1)
                    {
                        Graphics::DrawRect(drawX, drawY, cellSize, frameWidth, Color::White);
                    }
                    //範囲外の下側
                    if (localY == 2 && block.shape[localY][localX] == 1)
                    {
                        Graphics::DrawRect(drawX, frameY, cellSize, frameWidth, Color::White);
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
            for (int i = 0;i < 2;i++)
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
                            puzzleStartX +
                            gridX * (cellSize + cellSpacing);

                        const float drawY =
                            puzzleStartY +
                            gridY * (cellSize + cellSpacing);

                        //ブロックの描画
                        if (i == 0)
                        {
                            const ColorF frameColor =
                                (heldIdx != -1)
                                ? Color::Orange
                                : Color::Black;

                            Graphics::DrawImage(
                                drawX - frameWidth,
                                drawY - frameWidth,
                                cellSize + frameWidth * 2.0f,
                                cellSize + frameWidth * 2.0f,
                                baseTex,
                                frameColor);
                        }
                        //枠線の描画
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