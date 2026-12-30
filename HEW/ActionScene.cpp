#include "ActionScene.h"
#include "PuzzleScene.h"
#include "StageSelectScene.h"
#include "StageDraw.h"
#include "PuzzleConstants.h"
#include "Input.h"

#include <cstdlib>
#include <iostream>
#include <utility>
#include <cmath>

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

    // 左右が丸いたて長のカプセルを描く
    void DrawCapsule(float x, float y, float w, float h, const ColorF& color)
    {
        const float r = w * 0.5f;

        Graphics::DrawRect(x, y + r, w, h - r * 2.0f, color);

        const int rows = static_cast<int>(r);

        for (int i = 0; i < rows; ++i)
        {
            const float dy = r - (i + 0.5f);
            const float half = std::sqrt(r * r - dy * dy);

            Graphics::DrawRect(x + r - half, y + i, half * 2.0f, 1.0f, color);
            Graphics::DrawRect(
                x + r - half, y + h - 1.0f - i, half * 2.0f, 1.0f, color);
        }
    }

    // 左向きの三角形を描く（左端の中央が頂点）
    void DrawLeftTriangle(
        float x, float y, float w, float h, const ColorF& color)
    {
        const int rows = static_cast<int>(h);

        for (int i = 0; i < rows; ++i)
        {
            const float t = (i + 0.5f) / h;
            const float k = 1.0f - std::fabs(t * 2.0f - 1.0f);

            Graphics::DrawRect(x + w * (1.0f - k), y + i, w * k, 1.0f, color);
        }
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

    texPlayer = Graphics::LoadTexture(L"assets\\tama.png");
    texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");

    player.Init(texPlayer);
    ResetPlayerToStart();

    // パズル画面で作った盤面を、判定システムへ渡す
    BlockCell grid[GRID_WIDTH][GRID_HEIGHT];
    m_session->simulator.GetCurrentGridData(grid);
    judgeSystem.SetCompletedGrid(grid);

    tickManager.Reset();
    // ステージの 設定.csv の「ティック間隔(秒)」を使う
    tickManager.SetTickInterval(m_session->settings.tickInterval);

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
    // 【デバッグ用】Shift+C：ステージセレクトへすぐ戻る
    // ======================================
    if (Input::IsKeyHeld(Key::Shift) && Input::IsKeyPressed(Key::C))
    {
        SceneManager::ChangeScene(new StageSelectScene());
        return;
    }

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

            // スター3は、ステージの 設定.csv の条件で判定する
            bool star3Cleared = false;

            if (session.settings.star3Type ==
                StageSettings::Star3Type::BlockCount)
            {
                star3Cleared =
                    session.simulator.GetPlacedBlockCount() <=
                    session.settings.star3Value;
            }
            else
            {
                star3Cleared =
                    tickManager.GetTickLoopCount() <=
                    session.settings.star3Value;
            }

            if (star3Cleared)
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

    // ======================================
    // 画面の配置（1280x720の座標）
    // ======================================
    const float screenW = PuzzleConstants::WindowWidth;
    const float screenH = 720.0f;

    // ゲーム画面の白い枠
    const float frameX = 138.0f;
    const float frameY = 150.0f;
    const float frameW = 984.0f;
    const float frameH = 522.0f;

    // ステージ全体を、枠の高さに合わせて縮小する
    const float stageScale = frameH / 720.0f;

    // 上の再生バーと、列の色ブロック
    const float barX = 150.0f;
    const float barY = 15.0f;
    const float barW = 980.0f;
    const float barH = 28.0f;
    const float barInset = 5.0f;

    const float boxSpacing = 27.0f;
    const float boxWidth =
        (barW - (GRID_WIDTH - 1) * boxSpacing) / GRID_WIDTH;
    const float boxY = 55.0f;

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
    // 背景
    // ======================================
    Graphics::DrawRect(
        0.0f, 0.0f, screenW, screenH,
        ColorF(0.22f, 0.22f, 0.22f, 1.0f));

    // ======================================
    // 左：戻るボタン（いまは表示だけ。操作はQキー）
    // ======================================
    DrawCapsule(39.0f, 192.0f, 66.0f, 335.0f, Color::White);
    DrawLeftTriangle(48.0f, 332.0f, 48.0f, 56.0f, Color::Black);

    // ======================================
    // 上：再生バーと、列の色ブロック
    // ======================================
    const ComPtr<ID3D11ShaderResourceView> baseTex =
        (texWhite.Get() != nullptr)
        ? texWhite
        : texPlayer;

    texPaints = Graphics::LoadTexture(L"assets\\Paints-Sheet.png");

    BlockCell currentGrid[GRID_WIDTH][GRID_HEIGHT];
    session.simulator.GetCurrentGridData(currentGrid);

    const int currentTick = tickManager.GetCurrentTick();

    Graphics::DrawRect(barX, barY, barW, barH, Color::White);

    const float progress = tickManager.GetProgress();
    const float progressPosition =
        (currentTick - 1 + progress) / GRID_WIDTH;

    Graphics::DrawRect(
        barX + barInset,
        barY + barInset,
        (barW - barInset * 2.0f) * progressPosition,
        barH - barInset * 2.0f,
        Color::Black);

    // 判定中の列以外は薄く描く
    StageDraw::DrawColumnColors(
        currentGrid,
        baseTex,
        barX,
        boxY,
        boxWidth,
        boxSpacing,
        currentTick - 1,
        22.0f,
        7.0f);

    // ======================================
    // 中央：ゲーム画面（白い枠の中に、ステージ全体を縮小して描く）
    // ======================================
    Graphics::DrawRect(frameX, frameY, frameW, frameH, Color::White);

    StageDraw::StageView view;
    view.offsetX = frameX;
    view.offsetY = frameY;
    view.scale = stageScale;
    view.worldWidth = frameW / stageScale;

    view.texPaints = texPaints;
    view.world = StageDraw::WorldOfStage(session.stageIndex);

    StageDraw::DrawStage(
        session.stageGrid,
        texWhite,
        session.stageStarCollected,
        view,
        active);

    if (texPlayer.Get() != nullptr)
    {
        Graphics::DrawImage(
            frameX + player.GetX() * stageScale,
            frameY + player.GetY() * stageScale,
            player.GetWidth() * stageScale,
            player.GetHeight() * stageScale,
            texPlayer,
            Color::White);
    }

    // ======================================
    // 右：スター3種類の取得状況（上から スター1・2・3）
    // 仮の四角。画像ができたらDrawImageに差し替える
    // ======================================
    const bool starOn[3] = {
        session.stageStarCollected,
        session.clearStarCollected,
        session.tickStarCollected
    };

    // 絵具のスプライトは17x17。5倍にして、ドットをそろえる
    const float paintSize = 85.0f;
    const float paintX = 1209.0f - paintSize * 0.5f;
    const int paintWorld = StageDraw::WorldOfStage(session.stageIndex);

    for (int i = 0; i < 3; ++i)
    {
        const float paintY = 359.0f + (i - 1) * 131.5f - paintSize * 0.5f;

        StageDraw::DrawPaint(
            texPaints, paintWorld, starOn[i], paintX, paintY, paintSize);
    }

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
    const float starSize = 68.0f;
    const float starY = panelY + 145.0f;
    const float firstStarX = panelX + 125.0f;

    const bool stars[3] = {
        session.stageStarCollected,
        session.clearStarCollected,
        session.tickStarCollected
    };

    for (int i = 0; i < 3; i++)
    {
        StageDraw::DrawPaint(
            texPaints,
            StageDraw::WorldOfStage(session.stageIndex),
            stars[i],
            firstStarX + i * 150.0f,
            starY,
            starSize);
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