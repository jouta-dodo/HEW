#pragma once

#include <memory>

#include "Scene.h"
#include "Player.h"
#include "BlockOperation.h"
#include "StageSession.h"
#include "Graphics.h"

// ======================================================================
// PuzzleScene：パズル配置画面
//
// 操作:
//   W/A/S/D ... 選択・移動    Space ... 掴む／置く（ボタン選択時は決定）
//   C ... 掴んでいるブロックを置き場に戻す
//   R ... パズルをリセット    E ... アクション画面へ
//   Tab ... 下部3ボタン選択の切替（A/Dで選択、Space/Enterで決定）
//
// 注意:
//   ・SceneManager::ChangeScene は予約だけ。実際の切り替えと Init は次のフレームの頭。
//     呼んだ後は、すぐ return する。
//   ・シーンをまたいで残すデータは StageSession に置く。
// ======================================================================

class PuzzleScene : public IScene
{
public:
    explicit PuzzleScene(std::shared_ptr<StageSession> session);

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    enum class BottomButton
    {
        StageSelect = 0,
        ActionScene = 1,
        ResetPuzzle = 2,
        Count = 3
    };

    // PlacementSimulator の取得状況を、右下のブロック置き場の表示へ反映する
    void SyncSourceBlocks();

    // 左上：アクション画面の縮小プレビュー（白枠いっぱいに収まる倍率で描画）
    void DrawStagePreview(const StageSession& session);

    // 下部3ボタンの描画と選択枠表示
    void DrawBottomButtons();

    std::shared_ptr<StageSession> m_session;

    ComPtr<ID3D11ShaderResourceView> texPlayer;
    ComPtr<ID3D11ShaderResourceView> texWhite;
    //ComPtr<ID3D11ShaderResourceView> texBlock;
    ComPtr<ID3D11ShaderResourceView> texSelect;
    ComPtr<ID3D11ShaderResourceView> texAction;
    ComPtr<ID3D11ShaderResourceView> texReset;

    // ステージ上に立っているプレイヤーの表示用
    Player player;

    // 右下のブロック置き場の表示
    BlockOperation bo;

    bool isSpacePressedLastFrame = false;
    bool isTabPressedLastFrame = false;
    bool isBottomButtonFocused = false;
    int selectedButtonIndex = static_cast<int>(BottomButton::ActionScene);

    // コンソールの盤面表示を更新するか
    bool needsRedraw = true;
};