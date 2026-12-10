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
    // セーブデータとは別の表示数です。ステージ31以降を表示する場合は値を増やします。
    static constexpr int DoorCount = 30;

    // 時計回りの6方向 × 各5ステージのワールド座標。
    // 配列の先頭からステージ1?30まで順番に対応します。
    // 描画時はこの座標からcameraX / cameraYを引いて画面座標へ変換します。
    float doorX[DoorCount] = {
        1600.0f, 1600.0f, 1600.0f, 1600.0f, 1600.0f,
        1903.0f, 2033.0f, 2163.0f, 2293.0f, 2424.0f,
        1903.0f, 2033.0f, 2163.0f, 2293.0f, 2424.0f,
        1600.0f, 1600.0f, 1600.0f, 1600.0f, 1600.0f,
        1297.0f, 1167.0f, 1037.0f, 907.0f, 776.0f,
        1297.0f, 1167.0f, 1037.0f, 907.0f, 776.0f
    };

    float doorY[DoorCount] = {
        670.0f, 520.0f, 370.0f, 220.0f, 70.0f,
        845.0f, 770.0f, 695.0f, 620.0f, 545.0f,
        1195.0f, 1270.0f, 1345.0f, 1420.0f, 1495.0f,
        1370.0f, 1520.0f, 1670.0f, 1820.0f, 1970.0f,
        1195.0f, 1270.0f, 1345.0f, 1420.0f, 1495.0f,
        845.0f, 770.0f, 695.0f, 620.0f, 545.0f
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

    void DrawDigit(int digit, float x, float y, float size, const ColorF& color);
    void DrawStageNumber(int number, float x, float y, float size, const ColorF& color);
    void DrawDoorStars(int stageIndex, float doorCenterX, float doorY);
    void DrawPauseMenu();

    bool IsOverlapping(float x1, float y1, float w1, float h1,
                       float x2, float y2, float w2, float h2);

public:
    void Init() override;
    void Update() override;
    void Draw() override;
};