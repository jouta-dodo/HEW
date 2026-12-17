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

    // ステージセレクトに配置するドアの数。
    // 1～30 が通常ステージ、31～33 が裏ステージ（中央に横一列）。
    static constexpr int DoorCount = 33;

    // 通常ステージの数。これより後ろのドアは裏ステージとして扱う。
    static constexpr int NormalStageCount = 30;

    // 【デバッグ用】true にすると、裏ステージを条件なしで開放する。
    // 本来の開放条件は「ステージ1～30をすべてクリア」。テスト後は false に戻すこと。
    static constexpr bool DebugUnlockAllStages = false;

    // 時計回りの6方向 × 各5ステージのワールド座標。
    // 配列の先頭からステージ1～30、続けて裏ステージ31～33に順番に対応します。

    
        // ===== 絵具（＝スター）による世界の開放 =====
    // 世界は5ステージずつ。0=赤, 1=青, 2=黄, 3=緑, 4=紫, 5=オレンジ（時計回りの順）。
    // 世界 w を開くのに必要な絵具の数は w × PaintStep（赤=0, 青=10, 黄=20, 緑=30 ...）。
    // 必要数を変えたいときは、この数字だけ直す。
    static constexpr int PaintStep = 10;

    // 【デバッグ用】絵具の数に足す数。テスト後は 0 に戻すこと。
    static constexpr int DebugExtraPaints = 0;

    // 開放段階：いま開いている世界の数（1〜6）。
    // 装飾の出現や差し替えは、この値を見て切り替える。
    int unlockStage = 1;

    float doorX[DoorCount] = {
        1600.0f, 1600.0f, 1600.0f, 1600.0f, 1600.0f,
        1903.0f, 2033.0f, 2163.0f, 2293.0f, 2424.0f,
        1903.0f, 2033.0f, 2163.0f, 2293.0f, 2424.0f,
        1600.0f, 1600.0f, 1600.0f, 1600.0f, 1600.0f,
        1297.0f, 1167.0f, 1037.0f, 907.0f, 776.0f,
        1297.0f, 1167.0f, 1037.0f, 907.0f, 776.0f,
        1400.0f, 1560.0f, 1720.0f   // 裏ステージ31～33（中央に横一列）
    };

    float doorY[DoorCount] = {
        670.0f, 520.0f, 370.0f, 220.0f, 70.0f,
        845.0f, 770.0f, 695.0f, 620.0f, 545.0f,
        1195.0f, 1270.0f, 1345.0f, 1420.0f, 1495.0f,
        1370.0f, 1520.0f, 1670.0f, 1820.0f, 1970.0f,
        1195.0f, 1270.0f, 1345.0f, 1420.0f, 1495.0f,
        845.0f, 770.0f, 695.0f, 620.0f, 545.0f,
        1120.0f, 1120.0f, 1120.0f   // 裏ステージ31～33（プレイヤー出現位置の少し下）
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

    // 0以上の整数を、centerX を中心にして描く（何桁でもよい）。
    // ドア上のステージ番号と、右上の合計スター数に使う。
    void DrawNumberCentered(int number, float centerX, float y, float size, const ColorF& color);

    // そのドアに入れるか。裏ステージ（31～33）は1～30をすべてクリアすると開く。
    bool IsDoorUnlocked(int stageIndex);
    // 持っている絵具（＝スターの合計）
    int GetPaintCount();

    // 世界 world（0〜5）が開いているか
    bool IsWorldOpen(int world);

    // 世界 world を解放できる条件「必要数の絵の具の数と前の世界のクリア」を満たしているか
    bool CanUnlockWorld(int world);

    // unlockStage を最新の状態に更新する
    void UpdateUnlockStage();

    void DrawDoorStars(int stageIndex, float doorCenterX, float doorY);
    void DrawPauseMenu();

    bool IsOverlapping(float x1, float y1, float w1, float h1,
                       float x2, float y2, float w2, float h2);

public:
    void Init() override;
    void Update() override;
    void Draw() override;
};