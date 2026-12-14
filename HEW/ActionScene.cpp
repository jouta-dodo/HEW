#include "ActionScene.h"
#include "PuzzleScene.h"
#include "StageSelectScene.h"
#include "StageDraw.h"
#include "PuzzleConstants.h"
#include "Input.h"

#include <cstdlib>
#include <iostream>
#include <utility>

namespace
{
    // 色付きオブジェクトが、いま判定中の色かどうか。
    bool IsTileActive(StageGrid::Tile tile, const CountJudgeMock& judge)
    {
        FrameworkColor target = FrameworkColor::None;

        switch (tile)
        {
        case StageGrid::Tile::Red:    target = FrameworkColor::Red;    break;
        case StageGrid::Tile::Blue:   target = FrameworkColor::Blue;   break;
        case StageGrid::Tile::Yellow: target = FrameworkColor::Yellow; break;
        case StageGrid::Tile::Purple: target = FrameworkColor::Purple; break;
        default:
            return false;
        }

        for (int i = 0; i < judge.GetLastJudgedColorCount(); ++i)
        {
            if (judge.GetLastJudgedColor(i) == target)
            {
                return true;
            }
        }

        return false;
    }
}

ActionScene::ActionScene(std::shared_ptr<StageSession> session)
    : m_session(std::move(session))
{
}

void ActionScene::ResetPlayerToStart()
{
    const StageGrid::Rect playerCell = m_session->stageGrid.GetPlayer();

    // プレイヤーの大きさは、CSVのplayerの幅と高さ（マス数）で決める。
    player.SetSize(
        m_session->stageGrid.ToWorldSize(playerCell.width),
        m_session->stageGrid.ToWorldSize(playerCell.height));

    player.SetPos(
        m_session->stageGrid.ToWorldX(playerCell.x),
        m_session->stageGrid.ToWorldY(playerCell.y));
    player.SetVelocityY(0.0f);
    player.SetGrounded(true);
    player.SetDead(false);
}

void ActionScene::Init()
{
    std::cout << " アクション画面初期化 \n";

    texPlayer = Graphics::LoadTexture(L"assets\\ui.png");
    texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");

    player.Init(texPlayer);
    ResetPlayerToStart();

    // パズル画面で作った盤面を、判定システムへ渡す
    BlockCell grid[GRID_WIDTH][GRID_HEIGHT];
    m_session->simulator.GetCurrentGridData(grid);
    judgeSystem.SetCompletedGrid(grid);

    tickManager.Reset();

    cameraX = 0.0f;
    resultShown = false;
    rWasPressed = false;

    system("cls");
    std::cout << " 【フェーズ: アクション・プレイ中】 \n";
    std::cout << "([Q] キーでパズル画面に戻ります)\n\n";
}

void ActionScene::Update()
{
    StageSession& session = *m_session;
    const StageGrid& stageGrid = session.stageGrid;

    // リザルト表示中は、Spaceでステージセレクトへ
    if (resultShown)
    {
        if (Input::IsKeyPressed(Key::Space))
        {
            SceneManager::ChangeScene(new StageSelectScene());
        }

        return;
    }

    

    // 当たり判定になる足場を集める。
    std::vector<Player::Solid> solids;

    // 常にある足場（灰色の足場）
    const std::vector<StageGrid::Rect>& platforms =
        stageGrid.GetGroundPlatforms();

    for (size_t i = 0; i < platforms.size(); ++i)
    {
        const StageGrid::Rect& p = platforms[i];

        solids.push_back({
            stageGrid.ToWorldX(p.x),
            stageGrid.ToWorldY(p.y),
            stageGrid.ToWorldSize(p.width),
            stageGrid.ToWorldSize(p.height) });
    }

    // 判定中の色の足場だけが、乗れるようになる。
    const std::vector<StageGrid::ColoredObject>& objects =
        stageGrid.GetColoredObjects();

    for (size_t i = 0; i < objects.size(); ++i)
    {
        const StageGrid::ColoredObject& object = objects[i];

        if (!IsTileActive(object.tile, judgeSystem))
        {
            continue;
        }

        solids.push_back({
            stageGrid.ToWorldX(object.bounds.x),
            stageGrid.ToWorldY(object.bounds.y),
            stageGrid.ToWorldSize(object.bounds.width),
            stageGrid.ToWorldSize(object.bounds.height) });
    }

    player.Update(
        PuzzleConstants::WindowWidth,
        720.0f,
        solids);

    // ======================================
    // カメラ
    // ======================================
    cameraX = player.GetX() -
        PuzzleConstants::WindowWidth * 0.5f;

    if (cameraX < 0.0f)
    {
        cameraX = 0.0f;
    }

    float stageRight = 0.0f;
    const std::vector<StageGrid::Rect>& walls = stageGrid.GetWalls();

    for (size_t i = 0; i < walls.size(); ++i)
    {
        const StageGrid::Rect& wall = walls[i];
        const float wallRight =
            stageGrid.ToWorldX(wall.x) +
            stageGrid.ToWorldSize(wall.width);

        if (wallRight > stageRight)
        {
            stageRight = wallRight;
        }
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

    // ======================================
    // Rキー：プレイヤーのリスタート
    // ======================================
    const bool rNow = (GetAsyncKeyState('R') & 0x8000) != 0;

    if (rNow && !rWasPressed)
    {
        ResetPlayerToStart();
    }

    rWasPressed = rNow;

    // ======================================
    // ティック更新と現在列の判定
    // ======================================
    tickManager.Update(
        1.0f / 60.0f,
        judgeSystem);

    // ======================================
    // Qキー：パズル画面へ戻る
    // ======================================
    if ((GetAsyncKeyState('Q') & 0x8000))
    {
        SceneManager::ChangeScene(new PuzzleScene(m_session));
        return;
    }

    // ======================================
    // スター1の取得判定
    // ======================================
    {
        const StageGrid::Rect starCell = stageGrid.GetStar();

        if (!session.stageStarCollected &&
            StageDraw::RectsOverlap(
                player.GetX(),
                player.GetY(),
                player.GetWidth(),
                player.GetHeight(),
                stageGrid.ToWorldX(starCell.x),
                stageGrid.ToWorldY(starCell.y),
                stageGrid.ToWorldSize(starCell.width),
                stageGrid.ToWorldSize(starCell.height)))
        {
            session.stageStarCollected = true;
            session.SaveProgress();
            std::cout << "\nスター1を獲得しました！\n";
        }
    }

    // ======================================
    // ゴール判定
    // ======================================
    {
        const StageGrid::Rect goalCell = stageGrid.GetGoal();

        if (StageDraw::RectsOverlap(
            player.GetX(),
            player.GetY(),
            player.GetWidth(),
            player.GetHeight(),
            stageGrid.ToWorldX(goalCell.x),
            stageGrid.ToWorldY(goalCell.y),
            stageGrid.ToWorldSize(goalCell.width),
            stageGrid.ToWorldSize(goalCell.height)))
        {
            session.clearStarCollected = true;

            if (tickManager.GetTickLoopCount() <= 5)
            {
                session.tickStarCollected = true;
            }

            session.SaveProgress();
            resultShown = true;
        }
    }
}

void ActionScene::Draw()
{
    StageSession& session = *m_session;

    StageDraw::DrawStarCount(session.CollectedStarCount());

    // ======================================
    // 判定中の色
    // ======================================
    StageDraw::ActiveColors active;

    const int judgedColorCount = judgeSystem.GetLastJudgedColorCount();

    for (int i = 0; i < judgedColorCount; i++)
    {
        switch (judgeSystem.GetLastJudgedColor(i))
        {
        case FrameworkColor::Red:
            active.red = true;
            break;

        case FrameworkColor::Blue:
            active.blue = true;
            break;

        case FrameworkColor::Yellow:
            active.yellow = true;
            break;

        case FrameworkColor::Purple:
            active.purple = true;
            break;

        default:
            break;
        }
    }

    // ======================================
    // ステージとプレイヤー
    // ======================================
    StageDraw::StageView view;
    view.cameraX = cameraX;

    StageDraw::DrawStage(
        session.stageGrid,
        texWhite,
        session.stageStarCollected,
        view,
        active);

    player.Draw(cameraX);

    // ======================================
    // 上部の再生バーと判定ブロック
    // ======================================
    const ComPtr<ID3D11ShaderResourceView> baseTex =
        (texWhite.Get() != nullptr)
        ? texWhite
        : texPlayer;

    BlockCell currentGrid[GRID_WIDTH][GRID_HEIGHT];
    session.simulator.GetCurrentGridData(currentGrid);

    const int currentTick = tickManager.GetCurrentTick();

    const float barMargin = 160.0f;   // 左右の余白
    const float barWidth =
        PuzzleConstants::WindowWidth - barMargin * 2.0f;
    const float barHeight = 8.0f;
    const float barX = barMargin;
    const float barY = 10.0f;

    const float boxSpacing = 6.0f;
    const float boxWidth =
        (barWidth - (GRID_WIDTH - 1) * boxSpacing) / GRID_WIDTH;
    const float boxY = barY + barHeight + 6.0f;

    Graphics::DrawRect(
        barX,
        barY,
        barWidth,
        barHeight,
        Color::White);

    // 判定中の列以外は薄く描く
    StageDraw::DrawColumnColors(
        currentGrid,
        baseTex,
        barX,
        boxY,
        boxWidth,
        boxSpacing,
        currentTick - 1);

    const float progress = tickManager.GetProgress();
    const float progressPosition =
        (currentTick - 1 + progress) / GRID_WIDTH;
    const float progressX =
        barX + barWidth * progressPosition;

    Graphics::DrawRect(
        barX,
        barY,
        progressX - barX,
        barHeight,
        Color::Black);

    // リザルトは一番手前に描く
    if (resultShown)
    {
        DrawResultOverlay();
    }
}

void ActionScene::DrawResultOverlay()
{
    const StageSession& session = *m_session;
    const int collectedCount = session.CollectedStarCount();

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

    Graphics::DrawRect(panelX, panelY, panelWidth, border, Color::Yellow);
    Graphics::DrawRect(
        panelX, panelY + panelHeight - border,
        panelWidth, border, Color::Yellow);
    Graphics::DrawRect(panelX, panelY, border, panelHeight, Color::Yellow);
    Graphics::DrawRect(
        panelX + panelWidth - border, panelY,
        border, panelHeight, Color::Yellow);

    // タイトルバー
    Graphics::DrawRect(
        panelX + 150.0f,
        panelY + 45.0f,
        380.0f,
        18.0f,
        Color::White);

    // 3種類のスター
    const float starSize = 64.0f;
    const float starY = panelY + 145.0f;
    const float firstStarX = panelX + 125.0f;

    const bool stars[3] = {
        session.stageStarCollected,
        session.clearStarCollected,
        session.tickStarCollected
    };

    for (int i = 0; i < 3; i++)
    {
        const ColorF starColor =
            stars[i]
            ? Color::Yellow
            : ColorF(0.25f, 0.25f, 0.25f, 1.0f);

        Graphics::DrawImage(
            firstStarX + i * 150.0f,
            starY,
            starSize,
            starSize,
            texWhite,
            starColor);
    }

    // 獲得数 / 3
    StageDraw::DrawDigit(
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

    StageDraw::DrawDigit(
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