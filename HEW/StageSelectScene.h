#pragma once
#include "Scene.h"
#include "Player.h"
#include "Graphics.h"
#include "SaveData.h"
#include "Input.h"

// ステージセレクト画面全体を表すクラス。
//
// ドア座標の指定方法:
//  1. doorX と doorY は同じ配列インデックスでステージ番号と対応します。
//     例: doorX[0] / doorY[0] はステージ1、doorX[29] / doorY[29] はステージ30です。
//     doorX[30] / doorY[30] は虹の扉（中に裏ステージ31～33が入る）です。
//  2. doorX はドアの左端、doorY はドアの上端のワールド座標です。
//  3. 左から時計回りにステージを並べる場合は、配列へこの順番で座標を追加します。
//  4. 中央付近を空けたい場合は、ドア座標から中央部へ近づかない位置へ配置します。
//  5. ドア間の重なりを防ぐには、doorX / doorY の間隔をドアサイズ以上空けます。
//
// doorWidth / doorHeight を変更すると、ドア本体と判定範囲の基準サイズが変わります。
// 入場判定には doorX - 30、doorY - 30 を基準に余白を加えています。
class StageSelectScene : public IScene
{
private:
    // プレイヤー本体とUIテクスチャ。
    Player player;
    ComPtr<ID3D11ShaderResourceView> texPlayer;
    ComPtr<ID3D11ShaderResourceView> texWhite;
    ComPtr<ID3D11ShaderResourceView> texFKey;
    ComPtr<ID3D11ShaderResourceView> texPaints;
    ComPtr<ID3D11ShaderResourceView> texGates;
    ComPtr<ID3D11ShaderResourceView> texLock;
    ComPtr<ID3D11ShaderResourceView> texRainbowParts;

    // 裏ステージの数と、全ステージの数
    static constexpr int SecretStageCount = 3;
    static constexpr int StageCount = 33;

    // ステージセレクトに配置するドアの数。
    // 0～29 が通常ステージ、30 が虹の扉（中に裏ステージ31～33が入る）。
    static constexpr int DoorCount = 31;

    // 通常ステージの数。これより後ろのステージは裏ステージとして扱う。
    static constexpr int NormalStageCount = 30;

    // 虹の扉のドア番号（ドアの配列の一番最後）
    static constexpr int SecretDoorIndex = 30;

    // 虹の扉が開く、絵具の必要数。0なら、ステージ1～30のクリアだけで開く。
    static constexpr int SecretRequiredPaints = 0;

    // 【デバッグ用】true にすると、すべての扉を条件なしで開放する。
    // 本来の開放条件は「世界ごとの条件」と「虹の扉はステージ1～30をすべてクリア」。
    // テスト後は false に戻すこと。
    static constexpr bool DebugUnlockAllStages = false;

    // ===== 絵具（＝スター）による世界の開放 =====
    // 世界は5ステージずつ。0=赤, 1=青, 2=黄, 3=緑, 4=紫, 5=オレンジ（時計回りの順）。
    // 世界 w を開くのに必要な絵具の数は w × PaintStep（赤=0, 青=10, 黄=20, 緑=30 ...）。
    // 必要数を変えたいときは、この数字だけ直す。
    static constexpr int PaintStep = 10;

    // 【デバッグ用】絵具の数に足す数。テスト後は 0 に戻すこと。
    static constexpr int DebugExtraPaints = 0;

    // 開放段階：いま開いている世界の数（1～6）。
    // 装飾の出現や差し替えは、この値を見て切り替える。
    int unlockStage = 1;

    // 時計回りの6方向 × 各5ステージのワールド座標。
    // 配列の先頭からステージ1～30、最後が虹の扉に対応します。
    // ※通常ステージ1～30は、Init() の useRowLayout が true の間は横並びの座標で上書きされます。
    // 描画時はこの座標からcameraX / cameraYを引いて画面座標へ変換します。
    float doorX[DoorCount] = {
        1600.0f, 1600.0f, 1600.0f, 1600.0f, 1600.0f,
        1903.0f, 2033.0f, 2163.0f, 2293.0f, 2424.0f,
        1903.0f, 2033.0f, 2163.0f, 2293.0f, 2424.0f,
        1600.0f, 1600.0f, 1600.0f, 1600.0f, 1600.0f,
        1297.0f, 1167.0f, 1037.0f, 907.0f, 776.0f,
        1297.0f, 1167.0f, 1037.0f, 907.0f, 776.0f,
        1560.0f   // 虹の扉（中央）
    };

    float doorY[DoorCount] = {
        670.0f, 520.0f, 370.0f, 220.0f, 70.0f,
        845.0f, 770.0f, 695.0f, 620.0f, 545.0f,
        1195.0f, 1270.0f, 1345.0f, 1420.0f, 1495.0f,
        1370.0f, 1520.0f, 1670.0f, 1820.0f, 1970.0f,
        1195.0f, 1270.0f, 1345.0f, 1420.0f, 1495.0f,
        845.0f, 770.0f, 695.0f, 620.0f, 545.0f,
        1120.0f   // 虹の扉（プレイヤー出現位置の少し下）
    };

    float doorWidth = 80.0f;
    float doorHeight = 100.0f;
    float cameraX = 0.0f;
    float cameraY = 0.0f;
    bool fWasPressed = false;
    bool playerNearDoor = false;
    SaveData saveData;

    ComPtr<ID3D11ShaderResourceView> texGameReturn;
    ComPtr<ID3D11ShaderResourceView> texTitleReturn;
    bool menuOpen = false;
    int menuSelection = 0;
    bool tabWasPressed = false;
    bool menuUpWasPressed = false;
    bool menuDownWasPressed = false;
    bool menuConfirmWasPressed = false;

    // 最後に入ったドアの番号（-1 は、まだ入っていない）。
    // ステージから戻ってきた時、このドアの前に猫を置く。
    static int s_lastDoor;

    // ステージに入る直前に、どの扉が開いていたかを覚えておく。
    // 戻ってきた時に比べて、新しく開いた扉に解放の演出を出す。
    static bool s_hasSnapshot;
    static bool s_unlockedBefore[DoorCount];

    // 解放の演出（新しく開いた扉へカメラが寄って、鍵が外れて落ちる）
    enum class UnlockPhase { None, CameraTo, Unlocking, Falling, CameraBack };
    UnlockPhase unlockPhase = UnlockPhase::None;
    int unlockFrame = 0;
    int unlockQueue[DoorCount] = {};
    int unlockQueueCount = 0;
    int unlockQueuePos = 0;
    float camFromX = 0.0f;
    float camFromY = 0.0f;
    float camToX = 0.0f;
    float camToY = 0.0f;
    float followCamX = 0.0f;
    float followCamY = 0.0f;

    // 演出の最中なら true（この間は操作できない）
    bool UpdateUnlockEffect();
    void StartCameraMove(float toX, float toY);
    void GetDoorCamera(int door, float& x, float& y) const;
    void DrawUnlockingLock(int door, float gateX, float gateY, float gateSize);

    // 虹の扉を開いた時の、裏ステージ選択メニューの状態
    bool secretMenuOpen = false;
    int secretSelection = 0;
    bool secretLeftWasPressed = false;
    bool secretRightWasPressed = false;
    bool secretConfirmWasPressed = false;
    bool secretCancelWasPressed = false;

    // 0以上の整数を、centerX を中心にして描く（何桁でもよい）。
    // ドア上のステージ番号と、右上の合計スター数に使う。
    void DrawNumberCentered(int number, float centerX, float y, float size, const ColorF& color);

    // そのドアに入れるか。虹の扉は1～30をすべてクリアすると開く。
    bool IsDoorUnlocked(int stageIndex);

    // 持っている絵具（＝スターの合計）
    int GetPaintCount();

    // 世界 world（0～5）が開いているか
    bool IsWorldOpen(int world);

    // 世界 world を解放できる条件「必要数の絵の具の数と前の世界のクリア」を満たしているか
    bool CanUnlockWorld(int world);

    // unlockStage を最新の状態に更新する
    void UpdateUnlockStage();

    void DrawDoorStars(int stageIndex, float doorCenterX, float doorY);
    void DrawPauseMenu();

    // 虹の扉の中の、3つの裏ステージを選ぶメニュー
    void DrawSecretMenu();

    bool IsOverlapping(float x1, float y1, float w1, float h1,
        float x2, float y2, float w2, float h2);

public:
    void Init() override;
    void Update() override;
    void Draw() override;

    // 遷移演出で円が開く位置（猫の画面上の位置）
    void GetTransitionFocus(float& x, float& y) const override;
};