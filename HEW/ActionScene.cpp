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

// ===== リザルト画面の演出用 =====
namespace
{
    // 演出のタイミング（フレーム数。60で1秒）
    constexpr int ResultDimFrames = 30;          // 画面が暗くなる
    constexpr int ResultTitleStart = 30;         // タイトルが出始める
    constexpr int ResultTitleFrames = 20;
    constexpr int ResultRowStart = 60;           // 1行目が出る
    constexpr int ResultRowInterval = 25;        // 次の行までの間隔
    constexpr int ResultRowFrames = 14;
    constexpr int ResultButtonsStart = 145;      // ボタンが出始める
    constexpr int ResultButtonsFrames = 15;
    constexpr int ResultButtonsActiveFrame = 160; // ここから操作できる

    float Progress(int frame, int start, int length)
    {
        float t = static_cast<float>(frame - start) / static_cast<float>(length);
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        return t;
    }

    // 画像の大きさ（ピクセル）を調べる
    bool GetTextureSize(
        const ComPtr<ID3D11ShaderResourceView>& srv, float& w, float& h)
    {
        if (srv.Get() == nullptr)
        {
            return false;
        }

        ComPtr<ID3D11Resource> resource;
        srv->GetResource(&resource);

        ComPtr<ID3D11Texture2D> texture;
        if (FAILED(resource.As(&texture)))
        {
            return false;
        }

        D3D11_TEXTURE2D_DESC desc = {};
        texture->GetDesc(&desc);
        w = static_cast<float>(desc.Width);
        h = static_cast<float>(desc.Height);
        return true;
    }

    // 画像を target に近づける倍率。小さい画像は整数倍（ドット絵がにじまない）、
    // 大きい画像は縮小する。
    float FitScale(float size, float target)
    {
        if (size <= 0.0f)
        {
            return 1.0f;
        }
        if (size >= target)
        {
            return target / size;
        }
        const float s = std::floor(target / size);
        return s < 1.0f ? 1.0f : s;
    }

    // 5x7 のドット文字（35文字 = 7行 x 5列。# が塗る場所）
    const char* GlyphOf(char ch)
    {
        switch (ch)
        {
        case 'S': return ".####" "#...." "#...." ".###." "....#" "....#" "####.";
        case 'T': return "#####" "..#.." "..#.." "..#.." "..#.." "..#.." "..#..";
        case 'A': return ".###." "#...#" "#...#" "#####" "#...#" "#...#" "#...#";
        case 'G': return ".###." "#...#" "#...." "#.###" "#...#" "#...#" ".###.";
        case 'E': return "#####" "#...." "#...." "####." "#...." "#...." "#####";
        case 'C': return ".###." "#...#" "#...." "#...." "#...." "#...#" ".###.";
        case 'L': return "#...." "#...." "#...." "#...." "#...." "#...." "#####";
        case 'R': return "####." "#...#" "#...#" "####." "#.#.." "#..#." "#...#";
        case '!': return "..#.." "..#.." "..#.." "..#.." "..#.." "....." "..#..";
        default:  return nullptr;   // 空白など
        }
    }

    // ドット文字を描く。cell は1ドットの大きさ。幅を返す。
    float DrawPixelText(const char* text, float x, float y, float cell, const ColorF& color)
    {
        float cursorX = x;

        for (const char* p = text; *p != '\0'; ++p)
        {
            const char* glyph = GlyphOf(*p);

            if (glyph == nullptr)
            {
                cursorX += cell * 4.0f;
                continue;
            }

            for (int row = 0; row < 7; ++row)
            {
                int col = 0;
                while (col < 5)
                {
                    if (glyph[row * 5 + col] != '#')
                    {
                        ++col;
                        continue;
                    }

                    // 横につながっているドットは、1つの四角にまとめる
                    int end = col;
                    while (end < 5 && glyph[row * 5 + end] == '#')
                    {
                        ++end;
                    }

                    Graphics::DrawRect(
                        cursorX + col * cell, y + row * cell,
                        (end - col) * cell, cell, color);
                    col = end;
                }
            }

            cursorX += cell * 6.0f;
        }

        return cursorX - x - cell;
    }
}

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

    // リザルト画面の画像。ファイルが無ければ nullptr になり、仮の見た目になる
    texResultTitle = Graphics::LoadTexture(L"assets\\Result_Title.png");
    texResultLabel[0] = Graphics::LoadTexture(L"assets\\Result_Label1.png");
    texResultLabel[1] = Graphics::LoadTexture(L"assets\\Result_Label2.png");
    texResultLabel[2] = Graphics::LoadTexture(L"assets\\Result_Label3.png");
    texResultSelect = Graphics::LoadTexture(L"assets\\Result_Select.png");
    texResultRetry = Graphics::LoadTexture(L"assets\\Result_Retry.png");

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
    resultFrame = 0;
    resultSelection = 0;
    rWasPressed = false;

    system("cls");
    std::cout << " 【フェーズ: アクション・プレイ中】 \n";
    std::cout << "([Q] キーでパズル画面に戻ります)\n\n";
}

void ActionScene::Update()
{
    StageSession& session = *m_session;
    const StageGrid& stageGrid = session.stageGrid;

    // リザルトの最中。演出のあと、ボタンで「セレクトへ」「もう一度」を選ぶ
    if (resultShown)
    {
        ++resultFrame;

        const bool confirm =
            Input::IsKeyPressed(Key::Space) ||
            Input::IsKeyPressed(Key::Enter);

        // 演出の途中でSpace/Enterを押すと、最後まで飛ばす
        if (resultFrame < ResultButtonsActiveFrame)
        {
            if (confirm)
            {
                resultFrame = ResultButtonsActiveFrame;
            }
            return;
        }

        if (Input::IsKeyPressed(Key::Left) || Input::IsKeyPressed(Key::A))
        {
            resultSelection = 0;
        }
        if (Input::IsKeyPressed(Key::Right) || Input::IsKeyPressed(Key::D))
        {
            resultSelection = 1;
        }

        if (confirm)
        {
            if (resultSelection == 0)
            {
                SceneManager::ChangeScene(new StageSelectScene());
            }
            else
            {
                // もう一度：同じステージを、最初のパズルから
                SceneManager::ChangeScene(new PuzzleScene(
                    std::make_shared<StageSession>(m_session->stageIndex)));
            }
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
            resultFrame = 0;
            resultSelection = 0;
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
    const int f = resultFrame;

    const float screenW = 1280.0f;
    const float screenH = 720.0f;

    // 1. 画面を暗くする
    const float dim = Progress(f, 0, ResultDimFrames);
    Graphics::DrawRect(0.0f, 0.0f, screenW, screenH,
        ColorF(0.0f, 0.0f, 0.0f, 0.82f * dim));

    // 2. タイトル「STAGE CLEAR!」（画像があれば画像、無ければ仮のドット文字）
    const float titleAlpha = Progress(f, ResultTitleStart, ResultTitleFrames);
    float imgW = 0.0f;
    float imgH = 0.0f;
    if (titleAlpha > 0.0f && GetTextureSize(texResultTitle, imgW, imgH))
    {
        // 画像（Result_Title.png）。画像の大きさのまま、上の中央に置く
        const float drawW = imgW;
        const float drawH = imgH;

        Graphics::DrawImage(
            (screenW - drawW) * 0.5f, 60.0f, drawW, drawH,
            texResultTitle, ColorF(1.0f, 1.0f, 1.0f, titleAlpha));
    }
    else if (titleAlpha > 0.0f)
    {
        const char* title = "STAGE CLEAR!";
        const float cell = 9.0f;

        // 幅を測ってから、中央にそろえる
        const float titleWidth = 70.0f * cell;
        const float titleX = (screenW - titleWidth) * 0.5f;
        const float titleY = 70.0f;

        DrawPixelText(title, titleX + 5.0f, titleY + 5.0f, cell,
            ColorF(0.35f, 0.1f, 0.0f, titleAlpha));
        DrawPixelText(title, titleX, titleY, cell,
            ColorF(1.0f, 0.55f, 0.1f, titleAlpha));
    }

    // 3. 3つのスターの結果を、上から順に出す
    //    順番は「ステージクリア」「ステージ内獲得」「ティック以内にクリア」
    const bool got[3] = {
        session.clearStarCollected,
        session.stageStarCollected,
        session.tickStarCollected
    };
    const int world = StageDraw::WorldOfStage(session.stageIndex);

    const float paintSize = 68.0f;
    const float rowX = 380.0f;
    const float rowTop = 215.0f;
    const float rowPitch = 100.0f;

    for (int i = 0; i < 3; ++i)
    {
        const float p = Progress(f, ResultRowStart + i * ResultRowInterval, ResultRowFrames);
        if (p <= 0.0f)
        {
            continue;
        }

        const float rowY = rowTop + i * rowPitch;

        // 絵具は、小さいところから大きくなって出る
        const float size = paintSize * p;
        StageDraw::DrawPaint(
            texPaints, world, got[i],
            rowX + (paintSize - size) * 0.5f,
            rowY + (paintSize - size) * 0.5f,
            size);

        // 文字。画像（Result_Label1～3.png）があれば画像、無ければ仮の白い帯。
        // どちらも左から伸びて出る。取れていないスターは暗くする
        const ColorF labelColor = got[i]
            ? ColorF(1.0f, 1.0f, 1.0f, 1.0f)
            : ColorF(0.45f, 0.45f, 0.45f, 1.0f);

        float labelW = 0.0f;
        float labelH = 0.0f;
        if (GetTextureSize(texResultLabel[i], labelW, labelH))
        {
            // 高さが約40pxになる倍率。絵具の高さの中央にそろえる
            const float scale = FitScale(labelH, 40.0f);
            const float drawW = labelW * scale;
            const float drawH = labelH * scale;

            Graphics::DrawImageUV(
                rowX + 100.0f, rowY + (paintSize - drawH) * 0.5f,
                drawW * p, drawH,
                texResultLabel[i], 0.0f, 0.0f, p, 1.0f, labelColor);
        }
        else
        {
            Graphics::DrawRect(rowX + 100.0f, rowY + 23.0f, 420.0f * p, 22.0f, labelColor);
        }
    }

    // 4. ボタン2つ（セレクトへ／もう一度）
    const float buttonAlpha = Progress(f, ResultButtonsStart, ResultButtonsFrames);
    if (buttonAlpha > 0.0f)
    {
        const float buttonW = 240.0f;
        const float buttonH = 64.0f;
        const float buttonGap = 60.0f;
        const float buttonY = 540.0f;
        const float firstX = (screenW - (buttonW * 2.0f + buttonGap)) * 0.5f;

        for (int b = 0; b < 2; ++b)
        {
            const float x = firstX + b * (buttonW + buttonGap);

            // 選んでいるボタンには、水色の枠
            if (b == resultSelection)
            {
                Graphics::DrawRect(x - 6.0f, buttonY - 6.0f,
                    buttonW + 12.0f, buttonH + 12.0f,
                    ColorF(0.0f, 1.0f, 1.0f, buttonAlpha));
            }

            // ボタンの画像（Result_Select.png / Result_Retry.png）。
            // 白い背景と文字を含めた画像を、ボタンの大きさに合わせて描く。
            // 画像が無ければ、仮の白い四角。
            const ComPtr<ID3D11ShaderResourceView>& buttonTex =
                (b == 0) ? texResultSelect : texResultRetry;

            if (buttonTex.Get() != nullptr)
            {
                Graphics::DrawImage(x, buttonY, buttonW, buttonH,
                    buttonTex, ColorF(1.0f, 1.0f, 1.0f, buttonAlpha));
            }
            else
            {
                Graphics::DrawRect(x, buttonY, buttonW, buttonH,
                    ColorF(1.0f, 1.0f, 1.0f, buttonAlpha));
            }
        }
    }
}
