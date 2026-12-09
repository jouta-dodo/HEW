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
//
//   W/A/S/D ... 選択・移動    Space ... 掴む／置く
//   C ... 掴んでいるブロックを置き場に戻す
//   R ... パズルをリセット    E ... アクション画面へ
//
// 使い方:
//   SceneManager::ChangeScene(new PuzzleScene(session));
//
// 構成:
//   Update ... 入力を受けて session->simulator（盤面）を操作する
//   Draw   ... ステージ／パズル盤面（右上）／ブロック置き場（右下）を描く
//   盤面のデータは session->simulator が持つ。このシーンは入力と表示だけを担当する。
//   右下のブロック置き場の表示は、BlockOperation（bo）が担当する。
//
// 画面レイアウトを変える時（チームで合わせる部分）:
//   ・ステージ表示の位置・大きさ
//       Draw() 先頭の StageDraw::StageView（現在は等倍で表示している）
//   ・パズル盤面の位置・マスの大きさ
//       PuzzleConstants の CellSize / CellSpacing / RightMargin / PuzzleStartY
//   ・ブロック置き場の位置
//       BlockOperation::Draw の startX / startY と、
//       Draw() 内の sourceStartX / sourceStartY は同じ値にする（選択枠がずれる）。
//
// 注意:
//   ・SceneManager::ChangeScene は予約だけ。実際の切り替えと Init は次のフレームの頭。
//     呼んだ後は、すぐ return する。
//   ・パズルの盤面やスターのように、アクション画面にも渡したい値は
//     このシーンのメンバではなく、StageSession に置く。
// ======================================================================

class PuzzleScene : public IScene
{
public:
    explicit PuzzleScene(std::shared_ptr<StageSession> session);

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    // PlacementSimulator の取得状況を、右下のブロック置き場の表示へ反映する
    void SyncSourceBlocks();

    std::shared_ptr<StageSession> m_session;

    ComPtr<ID3D11ShaderResourceView> texPlayer;
    ComPtr<ID3D11ShaderResourceView> texWhite;

    // ステージ上に立っているプレイヤーの表示用
    Player player;

    // 右下のブロック置き場の表示
    BlockOperation bo;

    bool isSpacePressedLastFrame = false;

    // コンソールの盤面表示を更新するか
    bool needsRedraw = true;
};