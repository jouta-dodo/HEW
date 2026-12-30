#pragma once

#include <memory>

#include "Scene.h"
#include "Player.h"
#include "StageSession.h"
#include "CountJudgeMock.h"
#include "TickManager.h"
#include "Graphics.h"

// ======================================================================
// ActionScene：アクション画面
//
// 操作:
//   プレイヤーの移動・ジャンプ ... Player クラスに従う
//   R ... プレイヤーを開始位置へ戻す    Q ... パズル画面へ戻る
//
// 使い方:
//   SceneManager::ChangeScene(new ActionScene(session));
//
// 流れ:
//   Init   ... session->simulator の盤面を judgeSystem に渡し、
//              tickManager をリセットして、プレイヤーを開始位置に置く
//   Update ... プレイヤー更新 → ティック更新（判定中の色が決まる）
//              → スター取得判定 → ゴール判定
//   Draw   ... ステージとプレイヤー／上部の再生バーと判定ブロック／
//              ゴール後はリザルト表示（一番手前）
//
// このシーンが持つもの:
//   player / tickManager / judgeSystem / cameraX / resultShown
//   ティックと判定は、このシーンに入るたびに最初からやり直しになる。
//
// 仕様の注意:
//   ・スター3は、このシーンに入ってからのティックの周回数で判定する
//     （tickManager.GetTickLoopCount() <= 5）。パズルへ戻って入り直すと、数え直しになる。
//   ・ゴールに着くとリザルトが出て、Space でステージセレクトへ戻る。
//   ・上部バーの位置と幅は、Draw() 内の barMargin / barY などで変えられる。
//   ・SceneManager::ChangeScene は予約だけ。呼んだ後は、すぐ return する。
// ======================================================================

class ActionScene : public IScene
{
public:
    explicit ActionScene(std::shared_ptr<StageSession> session);

    void Init() override;
    void Update() override;
    void Draw() override;

private:
    // プレイヤーをステージの開始位置へ戻す
    void ResetPlayerToStart();

    void DrawResultOverlay();

    std::shared_ptr<StageSession> m_session;

    ComPtr<ID3D11ShaderResourceView> texPlayer;
    ComPtr<ID3D11ShaderResourceView> texWhite;

    ComPtr<ID3D11ShaderResourceView> texPaints;

    Player player;

    // ティックと判定は、アクション画面だけが持つ。
    // パズル画面へ戻って入り直すたびに、最初からやり直しになる。
    CountJudgeMock judgeSystem;
    TickManager tickManager;

    float cameraX = 0.0f;
    bool resultShown = false;
    bool rWasPressed = false;
};