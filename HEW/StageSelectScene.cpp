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

int StageSelectScene::s_lastDoor = -1;
bool StageSelectScene::s_hasSnapshot = false;
bool StageSelectScene::s_unlockedBefore[StageSelectScene::DoorCount] = {};

namespace
{
    // 演出の長さ（フレーム数。60フレームで1秒）
    constexpr int CameraMoveFrames = 30;   // カメラが動く（約0.5秒）
    constexpr int UnlockHoldFrames = 40;   // 鍵が外れた状態で止まる
    constexpr int LockFallFrames = 30;     // 鍵が落ちて消える
    constexpr float LockFallDistance = 70.0f;

    float EaseInOutQuad(float t)
    {
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        if (t < 0.5f)
        {
            return 2.0f * t * t;
        }
        const float u = 1.0f - t;
        return 1.0f - 2.0f * u * u;
    }
}

// その扉が画面の中央に来るカメラ位置
void StageSelectScene::GetDoorCamera(int door, float& x, float& y) const
{
    x = doorX[door] + doorWidth * 0.5f - PuzzleConstants::WindowWidth * 0.5f;
    y = doorY[door] + doorHeight * 0.5f - 360.0f;
    if (x < 0.0f) x = 0.0f;
    if (x > 3200.0f - PuzzleConstants::WindowWidth) x = 3200.0f - PuzzleConstants::WindowWidth;
    if (y < 0.0f) y = 0.0f;
    if (y > 2040.0f - 720.0f) y = 2040.0f - 720.0f;
}

// 今のカメラ位置から、(toX,toY) へ動かし始める
void StageSelectScene::StartCameraMove(float toX, float toY)
{
    camFromX = cameraX;
    camFromY = cameraY;
    camToX = toX;
    camToY = toY;
    unlockFrame = 0;
    unlockPhase = UnlockPhase::CameraTo;
}

bool StageSelectScene::UpdateUnlockEffect()
{
    // 演出の予定がなく、戻りのカメラも終わっていれば、何もしない
    if (unlockPhase == UnlockPhase::None && unlockQueuePos >= unlockQueueCount)
    {
        return false;
    }

    // 演出が終わった時にFを押したままでも、扉に入り直さないようにする
    fWasPressed = (GetAsyncKeyState('F') & 0x8000) != 0;
    playerNearDoor = false;   // 演出の間は、Fキーの表示を消す

    if (unlockPhase == UnlockPhase::None)
    {
        // 演出の開始：今のカメラ位置（猫に合わせた位置）を覚えて、最初の扉へ寄る
        followCamX = cameraX;
        followCamY = cameraY;

        float tx = 0.0f;
        float ty = 0.0f;
        GetDoorCamera(unlockQueue[unlockQueuePos], tx, ty);
        StartCameraMove(tx, ty);
    }

    ++unlockFrame;

    switch (unlockPhase)
    {
    case UnlockPhase::CameraTo:
    case UnlockPhase::CameraBack:
    {
        const float t = EaseInOutQuad(
            static_cast<float>(unlockFrame) / CameraMoveFrames);
        cameraX = camFromX + (camToX - camFromX) * t;
        cameraY = camFromY + (camToY - camFromY) * t;

        if (unlockFrame >= CameraMoveFrames)
        {
            cameraX = camToX;
            cameraY = camToY;
            unlockFrame = 0;

            if (unlockPhase == UnlockPhase::CameraTo)
            {
                // 鍵が外れる。ここで鍵が外れる音を鳴らす（音の仕組みを入れたらここに追加）
                unlockPhase = UnlockPhase::Unlocking;
            }
            else
            {
                unlockPhase = UnlockPhase::None;   // すべて終わり。操作できるようになる
            }
        }
        break;
    }

    case UnlockPhase::Unlocking:
        if (unlockFrame >= UnlockHoldFrames)
        {
            unlockFrame = 0;
            unlockPhase = UnlockPhase::Falling;
        }
        break;

    case UnlockPhase::Falling:
        if (unlockFrame >= LockFallFrames)
        {
            ++unlockQueuePos;

            if (unlockQueuePos < unlockQueueCount)
            {
                // まだ開く扉があれば、次の扉へカメラを動かす
                float tx = 0.0f;
                float ty = 0.0f;
                GetDoorCamera(unlockQueue[unlockQueuePos], tx, ty);
                StartCameraMove(tx, ty);
            }
            else
            {
                // 終わったら、猫の位置にカメラを戻す
                StartCameraMove(followCamX, followCamY);
                unlockPhase = UnlockPhase::CameraBack;
            }
        }
        break;

    default:
        break;
    }

    return true;
}

// 解放の演出の対象になっている扉の、鍵を描く。
// 順番が来るまでは鎖の鍵、外れたら開いた鍵、そのあと下へ落ちながら消える。
void StageSelectScene::DrawUnlockingLock(int door, float gateX, float gateY, float gateSize)
{
    int index = -1;
    for (int k = 0; k < unlockQueueCount; ++k)
    {
        if (unlockQueue[k] == door)
        {
            index = k;
            break;
        }
    }

    // 対象ではない、または、もう終わった扉
    if (index < 0 || index < unlockQueuePos)
    {
        return;
    }

    bool opened = false;
    float offsetY = 0.0f;
    float alpha = 1.0f;

    if (index == unlockQueuePos)
    {
        if (unlockPhase == UnlockPhase::Unlocking)
        {
            opened = true;
        }
        else if (unlockPhase == UnlockPhase::Falling)
        {
            const float t = static_cast<float>(unlockFrame) / LockFallFrames;
            opened = true;
            offsetY = LockFallDistance * t * t;
            alpha = 1.0f - t;
        }
    }

    if (texLock.Get() == nullptr)
    {
        return;
    }

    const float u0 = opened ? 0.5f : 0.0f;
    const float u1 = opened ? 1.0f : 0.5f;

    Graphics::DrawImageUV(
        gateX, gateY + offsetY, gateSize, gateSize,
        texLock, u0, 0.0f, u1, 1.0f,
        ColorF(1.0f, 1.0f, 1.0f, alpha));
}

void StageSelectScene::GetTransitionFocus(float& x, float& y) const
{
    x = player.GetX() + player.GetWidth() * 0.5f - cameraX;
    y = player.GetY() + player.GetHeight() * 0.5f - cameraY;
}

void StageSelectScene::Init()
{
    std::cout << "=== ステージセレクト初期化 ===\n";

    texPlayer = Graphics::LoadTexture(L"assets\\tama.png");
    texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");
    texFKey = Graphics::LoadTexture(L"assets\\F_key_01.png");
    texPaints = Graphics::LoadTexture(L"assets\\Paints-Sheet.png");
    texRainbowParts = Graphics::LoadTexture(L"assets\\Rainbow-Parts.png");
    texGameReturn = Graphics::LoadTexture(L"assets\\Game_Modoru.png");
    texTitleReturn = Graphics::LoadTexture(L"assets\\Title_Modoru.png");
    texGates = Graphics::LoadTexture(L"assets\\Gates-Sheet.png");
    texLock = Graphics::LoadTexture(L"assets\\Lock-Sheet.png");
    saveData.Load();
    UpdateUnlockStage();

    // ステージから戻ってきた時、新しく開いた扉があれば演出の予定に入れる
    unlockPhase = UnlockPhase::None;
    unlockFrame = 0;
    unlockQueueCount = 0;
    unlockQueuePos = 0;
    if (s_hasSnapshot)
    {
        for (int i = 0; i < DoorCount; ++i)
        {
            if (IsDoorUnlocked(i) && !s_unlockedBefore[i])
            {
                unlockQueue[unlockQueueCount++] = i;
            }
        }
        s_hasSnapshot = false;
    }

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

            // 虹の扉（ドア番号30）はヘッダーの座標のまま使う
            if (arm >= 6)
            {
                break;
            }

            doorX[i] = armX[arm] + (slot - 2) * doorPitch;
            doorY[i] = armY[arm];
        }
    }

    player.Init(texPlayer);
    if (s_lastDoor >= 0 && s_lastDoor < DoorCount)
    {
        // ステージから戻ってきた時は、入ったドアの前に猫を置く
        player.SetPos(
            doorX[s_lastDoor] + doorWidth * 0.5f - player.GetWidth() * 0.5f,
            doorY[s_lastDoor] + doorHeight - player.GetHeight());
    }
    else
    {
        player.SetPos(1550.0f, 970.0f);
    }
    player.SetVelocityY(0.0f);
    player.SetGrounded(false);

    // カメラも、猫の位置に合わせておく（演出で円を開く位置に使う）
    cameraX = player.GetX() - PuzzleConstants::WindowWidth * 0.5f;
    cameraY = player.GetY() - 360.0f;
    if (cameraX < 0.0f) cameraX = 0.0f;
    if (cameraX > 3200.0f - PuzzleConstants::WindowWidth) cameraX = 3200.0f - PuzzleConstants::WindowWidth;
    if (cameraY < 0.0f) cameraY = 0.0f;
    if (cameraY > 2040.0f - 720.0f) cameraY = 2040.0f - 720.0f;

    // 入る時にFを押したままでも、すぐ反応しないようにする
    fWasPressed = (GetAsyncKeyState('F') & 0x8000) != 0;
    menuOpen = false;
    menuSelection = 0;
    tabWasPressed = false;
    menuUpWasPressed = false;
    menuDownWasPressed = false;
    menuConfirmWasPressed = false;
    secretMenuOpen = false;
    secretSelection = 0;

    // 初期プレイヤー位置は3200×2040マップの中央付近です。
    // ドア座標へ移動する場合は、プレイヤーの中心ではなく左上座標を基準にします。
}

void StageSelectScene::Update()
{
    // 鍵が外れる演出の最中は、操作できない
    if (UpdateUnlockEffect())
    {
        return;
    }

    // 裏ステージ選択メニュー（虹の扉でFを押すと開く）。
    // A/Dで選んで、F・Space・Enterで決定、Q・Escで閉じる。
    if (secretMenuOpen)
    {
        const bool leftIsPressed =
            (GetAsyncKeyState('A') & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
        const bool rightIsPressed =
            (GetAsyncKeyState('D') & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
        const bool confirmIsPressed =
            (GetAsyncKeyState('F') & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        const bool cancelIsPressed =
            (GetAsyncKeyState('Q') & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

        if (leftIsPressed && !secretLeftWasPressed)
        {
            secretSelection =
                (secretSelection + SecretStageCount - 1) % SecretStageCount;
        }

        if (rightIsPressed && !secretRightWasPressed)
        {
            secretSelection = (secretSelection + 1) % SecretStageCount;
        }

        if (cancelIsPressed && !secretCancelWasPressed)
        {
            secretMenuOpen = false;
        }
        else if (confirmIsPressed && !secretConfirmWasPressed)
        {
            SceneManager::ChangeScene(
                new PuzzleScene(std::make_shared<StageSession>(
                    NormalStageCount + secretSelection)));
            return;
        }

        secretLeftWasPressed = leftIsPressed;
        secretRightWasPressed = rightIsPressed;
        secretConfirmWasPressed = confirmIsPressed;
        secretCancelWasPressed = cancelIsPressed;
        fWasPressed = (GetAsyncKeyState('F') & 0x8000) != 0;
        return;
    }

    const bool tabIsPressed =
        (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;

    if (tabIsPressed && !tabWasPressed)
    {
        menuOpen = !menuOpen;
    }

    tabWasPressed = tabIsPressed;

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

                        // 解放の演出（カメラが寄って、鍵が外れて落ちる）を予約する。
                        // 演出が終わってから、もう一度Fで入る。
                        unlockPhase = UnlockPhase::None;
                        unlockFrame = 0;
                        unlockQueueCount = 0;
                        unlockQueuePos = 0;
                        unlockQueue[unlockQueueCount++] = i;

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
            // 戻ってきた時に、このドアの前へ猫を置くために覚えておく
            s_lastDoor = i;

            // 入る前に開いていた扉を覚える（戻ってきた時に、新しく開いた扉を調べる）
            for (int k = 0; k < DoorCount; ++k)
            {
                s_unlockedBefore[k] = IsDoorUnlocked(k);
            }
            s_hasSnapshot = true;

            if (i == SecretDoorIndex)
            {
                // 虹の扉：裏ステージ選択メニューを開く
                secretMenuOpen = true;
                secretSelection = 0;

                // 開いた時に押しているキーは、離すまで反応させない
                secretLeftWasPressed = true;
                secretRightWasPressed = true;
                secretConfirmWasPressed = true;
                secretCancelWasPressed = true;
            }
            else
            {
                SceneManager::ChangeScene(
                    new PuzzleScene(std::make_shared<StageSession>(i)));
            }

            fWasPressed = fIsPressed;
            return;
        }

        if (isNearDoor)
        {
            playerNearDoor = true;
        }
    }

    // Fを押したままでも、次のフレームで「押した瞬間」にならないようにする。
    // （解放した直後に、そのまま扉へ入ってしまうのを防ぐ）
    fWasPressed = fIsPressed;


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

    // 虹の扉：ステージ1～30をすべてクリアして、絵具が必要数以上なら開く
    for (int i = 0; i < NormalStageCount; i++)
    {
        if (!saveData.GetStageData(i).isCleared)
        {
            return false;
        }
    }
    return GetPaintCount() >= SecretRequiredPaints;
}

int StageSelectScene::GetPaintCount()
{
    int total = DebugExtraPaints;
    for (int i = 0; i < StageCount; i++)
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
        for (int i = 0; i < StageCount; i++)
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
            StageCount * 3,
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

            const int world = StageDraw::WorldOfStage(i);   // 0〜5、裏ステージは6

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

            // 扉と鍵のスプライト（17x17 を6倍の102px）。当たり判定の箱の下端・中央にそろえる
            const float gateSize = 102.0f;
            const float gateX =
                doorX[i] - cameraX + (doorWidth - gateSize) * 0.5f;
            const float gateY =
                doorY[i] - cameraY + doorHeight - gateSize;

            if (i == SecretDoorIndex)
            {
                // 虹の扉は、色ごとの世界をクリアすると色がつく。全部そろうと完成。
                // 世界ごとに、5ステージすべてクリア済みか調べる
                bool worldCleared[6];
                for (int w = 0; w < 6; w++)
                {
                    worldCleared[w] = true;
                    for (int s = 0; s < 5; s++)
                    {
                        if (!saveData.GetStageData(w * 5 + s).isCleared)
                        {
                            worldCleared[w] = false;
                            break;
                        }
                    }
                }

                StageDraw::DrawRainbowGate(
                    texGates, texRainbowParts, worldCleared,
                    gateX, gateY, gateSize);
            }
            else
            {
                StageDraw::DrawGate(texGates, world, false, gateX, gateY, gateSize);
            }

            // 閉じている扉には、鎖のかかった鍵を重ねる
            if (!isUnlocked)
            {
                StageDraw::DrawLock(texLock, 0, gateX, gateY, gateSize);

                // 世界の最初の扉の下に、必要な絵具の数を書く。条件を満たしていれば黄色、まだなら灰色
                if (i < NormalStageCount && (i % 5) == 0 && column >= 1)
                {
                    const bool ready = CanUnlockWorld(column);
                    const float centerX = doorX[i] - cameraX + doorWidth * 0.5f;
                    const float numberY = doorY[i] - cameraY + doorHeight + 12.0f;

                    // 灰色の絵具のアイコンと、必要な数
                    StageDraw::DrawPaint(
                        texPaints, column, false,
                        centerX - 52.0f, numberY + 3.0f, 34.0f);

                    DrawNumberCentered(
                        column * PaintStep,
                        centerX + 16.0f,
                        numberY,
                        20.0f,
                        ready ? Color::Yellow
                        : ColorF(0.7f, 0.7f, 0.7f, 1.0f));
                }
            }
            else
            {
                // 新しく開いた扉は、演出で鍵を外す
                DrawUnlockingLock(i, gateX, gateY, gateSize);
            }

            // ドアの上に、上から「ステージ番号」「星3つ」の順で表示する。
            // 虹の扉には出さない（中のメニューで見せる）。
            if (i < NormalStageCount)
            {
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

    if (secretMenuOpen)
    {
        DrawSecretMenu();
    }

    if (menuOpen)
    {
        DrawPauseMenu();
    }
}

void StageSelectScene::DrawSecretMenu()
{
    // 画面を暗くする
    Graphics::DrawRect(
        0.0f,
        0.0f,
        PuzzleConstants::WindowWidth,
        720.0f,
        ColorF(0.0f, 0.0f, 0.0f, 0.65f));

    const float cardW = 260.0f;
    const float cardH = 300.0f;
    const float cardGap = 50.0f;
    const float totalW =
        cardW * SecretStageCount + cardGap * (SecretStageCount - 1);
    const float startX = (PuzzleConstants::WindowWidth - totalW) * 0.5f;
    const float cardY = 210.0f;

    for (int k = 0; k < SecretStageCount; k++)
    {
        const int stageIndex = NormalStageCount + k;
        const float x = startX + k * (cardW + cardGap);
        const bool selected = (k == secretSelection);

        // 選択中は、水色の枠
        if (selected)
        {
            Graphics::DrawRect(
                x - 6.0f, cardY - 6.0f, cardW + 12.0f, cardH + 12.0f,
                Color::Cyan);
        }

        Graphics::DrawRect(
            x, cardY, cardW, cardH, ColorF(0.15f, 0.15f, 0.18f, 1.0f));

        // ステージ番号（31～33）
        DrawNumberCentered(
            stageIndex + 1, x + cardW * 0.5f, cardY + 40.0f, 40.0f,
            Color::White);

        // 絵具3つ（虹の色）
        const StageSaveData& data = saveData.GetStageData(stageIndex);
        const float paintSize = 51.0f;
        const float paintGap = 12.0f;
        const float paintTotal = paintSize * 3.0f + paintGap * 2.0f;

        StageDraw::DrawPaintRow(
            texPaints,
            6,
            data.star1_action,
            data.star2_puzzle,
            data.star3_time,
            x + (cardW - paintTotal) * 0.5f,
            cardY + 170.0f,
            paintSize,
            paintGap);

        // 決定のキーの絵
        if (selected && texFKey.Get() != nullptr)
        {
            Graphics::DrawImage(
                x + (cardW - 48.0f) * 0.5f,
                cardY + cardH - 62.0f,
                48.0f,
                48.0f,
                texFKey,
                Color::White);
        }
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

    // 絵具のスプライトは17x17。2倍にして34px
    const float starSize = 34.0f;
    const float starSpacing = 6.0f;
    const float totalWidth =
        starSize * 3.0f + starSpacing * 2.0f;
    const float startX = doorCenterX - totalWidth * 0.5f;

    StageDraw::DrawPaintRow(
        texPaints,
        StageDraw::WorldOfStage(stageIndex),
        collected[0], collected[1], collected[2],
        startX, doorY - 10.0f, starSize, starSpacing);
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