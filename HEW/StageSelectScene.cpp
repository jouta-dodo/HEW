#include "StageSelectScene.h"
#include "PuzzleScene.h"      //GameScene.hの代わり
#include "StageSession.h"     //追加
#include "TitleScene.h"
#include "PuzzleConstants.h"
#include "StageDraw.h"        // 数字の描画（StageDraw::DrawDigit）

// ワールド座標と画面座標を判定する補助関数。
// プレイヤーやドアの矩形範囲が重なっているかを確認します。

bool StageSelectScene::IsOverlapping(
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

void StageSelectScene::Init()
{
    std::cout << "=== ステージセレクト初期化 ===\n";

    texPlayer = Graphics::LoadTexture(L"assets\\tama.png");
    texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");
    texFKey = Graphics::LoadTexture(L"assets\\F_key_01.png");
    texGameReturn = Graphics::LoadTexture(L"assets\\Game_Modoru.png");
    texTitleReturn = Graphics::LoadTexture(L"assets\\Title_Modoru.png");
    saveData.Load();
    UpdateUnlockStage();

    // ======================================
// ドアの配置：デバッグ用の横並び
// 色ごとの5個を、横一列に並べる（左から順にステージ番号が増える）。
// 各色の3番目のドアは、元の6方向配置の位置のまま動かさない。
// false にすると、ヘッダーに書いた元の6方向配置に戻る。
// ======================================
    const bool useRowLayout = true;

    if (useRowLayout)
    {
        // 色ごとの、3番目のドアの左上の座標（赤・黄・緑・水色・青・ピンクの順）
        const float armX[6] = { 1600.0f, 2163.0f, 2163.0f, 1600.0f, 1037.0f, 1037.0f };
        const float armY[6] = { 370.0f, 695.0f, 1345.0f, 1670.0f, 1345.0f, 695.0f };

        // ドアの左端どうしの間隔
        const float doorPitch = 160.0f;

        for (int i = 0; i < DoorCount; ++i)
        {
            const int arm = i / 5;
            const int slot = i % 5;

            // 裏ステージ（31～33）はヘッダーの座標のまま使う
            if (arm >= 6)
            {
                break;
            }

            doorX[i] = armX[arm] + (slot - 2) * doorPitch;
            doorY[i] = armY[arm];
        }
    }

    player.Init(texPlayer);
    player.SetPos(1550.0f, 970.0f);
    player.SetVelocityY(0.0f);
    player.SetGrounded(false);
    cameraX = 0.0f;
    cameraY = 0.0f;
    fWasPressed = false;
    menuOpen = false;
    menuSelection = 0;
    tabWasPressed = false;
    menuUpWasPressed = false;
    menuDownWasPressed = false;
    menuConfirmWasPressed = false;

    // 初期プレイヤー位置は3200×2040マップの中央付近です。
    // ドア座標へ移動する場合は、プレイヤーの中心ではなく左上座標を基準にします。
}

void StageSelectScene::Update()
{
    const bool tabIsPressed =
        (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;

    if (tabIsPressed && !tabWasPressed)
    {
        menuOpen = !menuOpen;
    }

    tabWasPressed = tabIsPressed;

    if (menuOpen)
    if (menuOpen)
    {
        const bool upIsPressed =
            (GetAsyncKeyState('W') & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
        const bool downIsPressed =
            (GetAsyncKeyState('S') & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
        const bool confirmIsPressed =
            (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;

        if (upIsPressed && !menuUpWasPressed)
        {
            menuSelection = (menuSelection + 1) % 2;
        }

        if (downIsPressed && !menuDownWasPressed)
        {
            menuSelection = (menuSelection + 1) % 2;
        }

        if (confirmIsPressed && !menuConfirmWasPressed)
        {
            if (menuSelection == 0)
            {
                menuOpen = false;
            }
            else
            {
                SceneManager::ChangeScene(new TitleScene());
                return;
            }
        }

        menuUpWasPressed = upIsPressed;
        menuDownWasPressed = downIsPressed;
        menuConfirmWasPressed = confirmIsPressed;
        return;
    }

    menuUpWasPressed = false;
    menuDownWasPressed = false;
    menuConfirmWasPressed = false;

    // 10.0fはステージセレクト専用のプレイヤー移動量です。
    // 広いマップで移動しやすくするため、アクションステージの移動速度とは別管理です。
    float moveX = 0.0f;
    float moveY = 0.0f;

    // カメラ追従:
    // プレイヤー座標を画面中央へ置き、ワールドの端ではカメラを0または最大位置に固定します。

    if ((GetAsyncKeyState('A') & 0x8000) != 0)
    {
        moveX -= 10.0f;
    }
    if ((GetAsyncKeyState('D') & 0x8000) != 0)
    {
        moveX += 10.0f;
    }
    if ((GetAsyncKeyState('W') & 0x8000) != 0)
    {
        moveY -= 10.0f;
    }
    if ((GetAsyncKeyState('S') & 0x8000) != 0)
    {
        moveY += 10.0f;
    }

    const float worldWidth = 3200.0f;
    const float worldHeight = 2040.0f;

    float playerX = player.GetX() + moveX;
    float playerY = player.GetY() + moveY;

    if (playerX < 0.0f)
    {
        playerX = 0.0f;
    }
    if (playerX > worldWidth - player.GetWidth())
    {
        playerX = worldWidth - player.GetWidth();
    }
    if (playerY < 0.0f)
    {
        playerY = 0.0f;
    }
    if (playerY > worldHeight - player.GetHeight())
    {
        playerY = worldHeight - player.GetHeight();
    }

    player.SetPos(playerX, playerY);

    cameraX = player.GetX() -
        PuzzleConstants::WindowWidth * 0.5f;
    cameraY = player.GetY() - 360.0f;

    if (cameraX < 0.0f)
    {
        cameraX = 0.0f;
    }
    if (cameraX > worldWidth - PuzzleConstants::WindowWidth)
    {
        cameraX = worldWidth - PuzzleConstants::WindowWidth;
    }
    if (cameraY < 0.0f)
    {
        cameraY = 0.0f;
    }
    if (cameraY > worldHeight - 720.0f)
    {
        cameraY = worldHeight - 720.0f;
    }

    const bool fIsPressed =

        (GetAsyncKeyState('F') & 0x8000) != 0;

    playerNearDoor = false;

    for (int i = 0; i < DoorCount; i++)
    {
        const bool isNearDoor = IsOverlapping(
            player.GetX(),
            player.GetY(),
            player.GetWidth(),
            player.GetHeight(),
            doorX[i] - 30.0f,
            doorY[i] - 30.0f,
            doorWidth + 60.0f,
            doorHeight + 60.0f
        );

        const bool isUnlocked = IsDoorUnlocked(i);

        if (!isUnlocked)
        {
            // 青以降の世界の最初のドアは、近づいてFで解放できる
            const int world = i / 5;
            const bool isWorldFirstDoor =
                i < NormalStageCount && (i % 5) == 0 && world >= 1;

            if (isWorldFirstDoor && isNearDoor)
            {
                const bool canUnlock = CanUnlockWorld(world);

                // 条件を満たしているときだけ、Fキーの表示を出す
                if (canUnlock)
                {
                    playerNearDoor = true;
                }

                if (fIsPressed && !fWasPressed)
                {
                    if (canUnlock)
                    {
                        saveData.SetWorldUnlocked(world, true);
                        saveData.Save();
                        UpdateUnlockStage();
                        std::cout << "[解放] 世界" << (world + 1)
                            << "を解放しました。\n";
                    }
                    else
                    {
                        std::cout << "[解放] 絵具が足りないか、前の世界が未クリアです。"
                            << "（必要数 " << world * PaintStep
                            << " / 所持 " << GetPaintCount() << "）\n";
                    }
                }
            }
            continue;
        }

        if (isNearDoor && fIsPressed && !fWasPressed)
        {
            SceneManager::ChangeScene(
                new PuzzleScene(std::make_shared<StageSession>(i)));
            fWasPressed = fIsPressed;
            return;
        }

        if (isNearDoor)
        {
            playerNearDoor = true;
        }
    }

    
}

bool StageSelectScene::IsDoorUnlocked(int stageIndex)
{
    // デバッグ：全部開く
    if (DebugUnlockAllStages)
    {
        return true;
    }

    // 通常ステージ（1～30）
    if (stageIndex < NormalStageCount)
    {
        const int world = stageIndex / 5;
        const int slot = stageIndex % 5;

        // 世界そのものが開いていなければ入れない
        if (!IsWorldOpen(world))
        {
            return false;
        }

        // 世界の最初のステージは、世界が開いていれば入れる
        if (slot == 0)
        {
            return true;
        }

        // それ以外は、ひとつ前のステージをクリアしていれば入れる
        return saveData.GetStageData(stageIndex - 1).isCleared;
    }

    // 裏ステージ：ステージ1～30がすべてクリア済み（ゴール到達）なら開く
    for (int i = 0; i < NormalStageCount; i++)
    {
        if (!saveData.GetStageData(i).isCleared)
        {
            return false;
        }
    }
    return true;
}

int StageSelectScene::GetPaintCount()
{
    int total = DebugExtraPaints;
    for (int i = 0; i < DoorCount; i++)
    {
        total += saveData.GetStageData(i).earnedStars;
    }
    return total;
}

bool StageSelectScene::IsWorldOpen(int world)
{
    // 最初の世界（赤）は最初から開いている
    if (world <= 0 || DebugUnlockAllStages)
    {
        return true;
    }

    // それ以外は、近づいてFで解放した世界だけ開く
    return saveData.IsWorldUnlocked(world);
}

bool StageSelectScene::CanUnlockWorld(int world)
{
    if (world <= 0 || world >= 6)
    {
        return false;
    }

    // 絵具が足りているか
    if (GetPaintCount() < world * PaintStep)
    {
        return false;
    }

    // ひとつ前の世界の5ステージを、すべてクリアしているか
    for (int slot = 0; slot < 5; slot++)
    {
        if (!saveData.GetStageData((world - 1) * 5 + slot).isCleared)
        {
            return false;
        }
    }
    return true;
}

void StageSelectScene::UpdateUnlockStage()
{
    // 開いている世界を先頭から数える（赤だけなら1、全部なら6）
    unlockStage = 1;
    for (int w = 1; w < 6; w++)
    {
        if (!IsWorldOpen(w))
        {
            break;
        }
        unlockStage = w + 1;
    }
}

void StageSelectScene::Draw()
{
    if (texWhite.Get() != nullptr)
    {
        int totalStars = 0;
        for (int i = 0; i < DoorCount; i++)
        {
            totalStars += saveData.GetStageData(i).earnedStars;
        }

        // 右上の「合計スター数 ― 最大スター数（ドア数×3）」。2桁以上でも表示できる。
        const float totalStarCenterX = 1130.0f;
        const float totalStarY = 28.0f;
        const float totalDigitSize = 24.0f;

        DrawNumberCentered(
            totalStars,
            totalStarCenterX,
            totalStarY,
            totalDigitSize,
            Color::White);
        Graphics::DrawRect(
            totalStarCenterX + 42.0f,
            totalStarY + 11.0f,
            18.0f,
            3.0f,
            Color::White);
        DrawNumberCentered(
            DoorCount * 3,
            totalStarCenterX + 102.0f,
            totalStarY,
            totalDigitSize,
            Color::White);

        // 世界の色：赤→青→黄→緑→紫→オレンジの順番で解放するように仮設定
        const ColorF doorColors[6] = {
            Color::Red,
            Color::Blue,
            Color::Yellow,
            Color::Green,
            ColorF(0.6f, 0.2f, 0.85f, 1.0f),   // 紫
            ColorF(1.0f, 0.55f, 0.0f, 1.0f)    // オレンジ
        };

        // 各ドアはワールド座標です。画面へ描画する際はcameraX / cameraYを引きます。
        // i / 5で時計回りの列番号を求め、列ごとの色を選択します。
        for (int i = 0; i < DoorCount; i++)
        {
            const int column = i / 5;
            const bool isUnlocked = IsDoorUnlocked(i);

            // ドアの色：通常ステージは世界の色、裏ステージは白
            ColorF doorColor = Color::White;
            if (i < NormalStageCount)
            {
                doorColor = doorColors[column];
            }

            if (i == 0)
            {
                Graphics::DrawImage(
                    -cameraX,
                    1980.0f - cameraY,
                    3200.0f,
                    60.0f,
                    texWhite,
                    ColorF(0.12f, 0.12f, 0.12f, 1.0f));
            }

            Graphics::DrawImage(
                doorX[i] - cameraX,
                doorY[i] - cameraY,
                doorWidth,
                doorHeight,
                texWhite,
                doorColor
            );

            // 閉じている扉は、黒い四角で覆う（のちほど鎖と鍵のスプライトに差し替える）。
// 周囲を少し残して、世界の色が縁に見えるようにしている。
            if (!isUnlocked)
            {
                const float inset = 8.0f;
                Graphics::DrawRect(
                    doorX[i] - cameraX + inset,
                    doorY[i] - cameraY + inset,
                    doorWidth - inset * 2.0f,
                    doorHeight - inset * 2.0f,
                    ColorF(0.0f, 0.0f, 0.0f, 1.0f));

                // 世界の最初のドアには、解放に必要な絵具の数を書く。
                // 条件を満たしていれば黄色、まだなら灰色。
                if (i < NormalStageCount && (i % 5) == 0 && column >= 1)
                {
                    const bool ready = CanUnlockWorld(column);
                    DrawNumberCentered(
                        column * PaintStep,
                        doorX[i] - cameraX + doorWidth * 0.5f,
                        doorY[i] - cameraY + doorHeight * 0.5f - 20.0f,
                        20.0f,
                        ready ? Color::Yellow
                        : ColorF(0.7f, 0.7f, 0.7f, 1.0f));
                }
            }

            // ドアの上に、上から「ステージ番号」「星3つ」の順で表示する
            DrawDoorStars(
                i,
                doorX[i] - cameraX + doorWidth * 0.5f,
                doorY[i] - cameraY - 42.0f);

            DrawNumberCentered(
                i + 1,
                doorX[i] - cameraX + doorWidth * 0.5f,
                doorY[i] - cameraY - 74.0f,
                20.0f,
                isUnlocked ? Color::White : ColorF(0.5f, 0.5f, 0.5f, 1.0f));
        }
        //開放段階で見た目が変わる装飾。
        // 開放段階に合わせて、世界の色が1つずつ増えていく。
        // 本番では、この DrawImage のテクスチャを装飾スプライトに差し替える。
        Graphics::DrawImage(
            1380.0f - cameraX,
            930.0f - cameraY,
            60.0f,
            60.0f,
            texWhite,
            doorColors[unlockStage - 1]);
    }

    player.Draw(cameraX, cameraY);

    if (playerNearDoor && texFKey.Get() != nullptr)
    {
        const float promptSize = 48.0f;
        Graphics::DrawImage(
            player.GetX() - cameraX +
                (player.GetWidth() - promptSize) * 0.5f,
            player.GetY() - cameraY - promptSize - 6.0f,
            promptSize,
            promptSize,
            texFKey,
            Color::White);
    }

    if (menuOpen)
    {
        DrawPauseMenu();
    }
}

void StageSelectScene::DrawPauseMenu()
{
    Graphics::DrawRect(
        0.0f,
        0.0f,
        PuzzleConstants::WindowWidth,
        720.0f,
        ColorF(0.0f, 0.0f, 0.0f, 0.45f));

    const float menuX = 440.0f;
    const float menuY = 280.0f;
    const float menuWidth = 400.0f;
    const float menuHeight = 75.0f;
    const float menuSpacing = 35.0f;
    ComPtr<ID3D11ShaderResourceView> menuTextures[2] = {
        texGameReturn,
        texTitleReturn
    };

    for (int i = 0; i < 2; i++)
    {
        const float y = menuY + i * (menuHeight + menuSpacing);
        const float scale = (i == menuSelection) ? 1.15f : 1.0f;
        const float drawWidth = menuWidth * scale;
        const float drawHeight = menuHeight * scale;
        const float drawX = menuX + (menuWidth - drawWidth) * 0.5f;
        const float drawY = y + (menuHeight - drawHeight) * 0.5f;

        if (menuTextures[i].Get() != nullptr)
        {
            Graphics::DrawImage(
                drawX,
                drawY,
                drawWidth,
                drawHeight,
                menuTextures[i],
                Color::White);
        }
    }
}

void StageSelectScene::DrawDoorStars(
    int stageIndex,
    float doorCenterX,
    float doorY)
{
    // stageIndexは0始まりです。
    // 1番目: star1_action、2番目: star2_puzzle、3番目: star3_timeです。

    if (texWhite.Get() == nullptr)
    {
        return;
    }

    const StageSaveData& stageData =
        saveData.GetStageData(stageIndex);
    const bool collected[3] = {
        stageData.star1_action,
        stageData.star2_puzzle,
        stageData.star3_time
    };

    const float starSize = 24.0f;
    const float starSpacing = 8.0f;
    const float totalWidth =
        starSize * 3.0f + starSpacing * 2.0f;
    const float startX = doorCenterX - totalWidth * 0.5f;

    for (int i = 0; i < 3; i++)
    {
        Graphics::DrawImage(
            startX + i * (starSize + starSpacing),
            doorY,
            starSize,
            starSize,
            texWhite,
            collected[i]
                ? Color::Yellow
                : ColorF(0.28f, 0.28f, 0.28f, 1.0f));
    }
}

void StageSelectScene::DrawNumberCentered(
    int number,
    float centerX,
    float y,
    float size,
    const ColorF& color)
{
    // 例: DrawNumberCentered(i + 1, ドアの中心X, y, 20.0f, Color::White);
    //     → ドアの中心にステージ番号（1～33）がそろう。
    // 1桁の見た目の幅は size × 1.18（StageDraw::DrawDigit の線の太さを含む）。

    if (number < 0)
    {
        number = 0;
    }

    // 桁を下の位から取り出す（0 は1桁の「0」）
    int digits[10];
    int digitCount = 0;
    do
    {
        digits[digitCount++] = number % 10;
        number /= 10;
    } while (number > 0 && digitCount < 10);

    const float digitWidth = size * 1.18f;
    const float gap = size * 0.4f;
    const float totalWidth =
        digitWidth * digitCount + gap * (digitCount - 1);
    float drawX = centerX - totalWidth * 0.5f;

    // 上の位から順に描く
    for (int i = digitCount - 1; i >= 0; i--)
    {
        StageDraw::DrawDigit(digits[i], drawX, y, size, color);
        drawX += digitWidth + gap;
    }
}
