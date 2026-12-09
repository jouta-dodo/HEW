#pragma once

#include "StageGrid.h"
#include "PlacementSimulator.h"
#include "SaveData.h"

// ======================================================================

// StageSession：1ステージ分の状態を、パズル画面に共有するようにする。
//
// 役割:
//   シーンは切り替えのたびに作り直される（古いシーンは破棄される）。
//   そのため「画面を行き来しても残したいデータ」はシーンのメンバではなく、
//   このクラスに置く。2つのシーンは同じ StageSession を shared_ptr で持つ。
//
// 
//   stageGrid ... 足場・ゴール・スター・色付きオブジェクトの配置
//   simulator ... パズル盤面とブロックの配置（PlacementSimulator）
//   saveData  ... セーブデータ
//   スターの取得フラグ ... stageStarCollected / clearStarCollected / tickStarCollected
//
// 使い方:
//   1. ステージ選択で、ステージ番号を渡して作る。
//      作る時にステージ配置のCSVとセーブデータを読み込み、取得済みスターを復元する。
//        auto session = std::make_shared<StageSession>(stageIndex);
//        SceneManager::ChangeScene(new PuzzleScene(session));
//
//   2. 画面を切り替える時は、同じ session を次のシーンに渡す。
//        SceneManager::ChangeScene(new ActionScene(m_session));
//
//   3. スターを取った時やクリアした時に、保存する。
//        session.SaveProgress();
//
// 注意:
//   ・ステージを選び直すと新しい StageSession が作られ、盤面は初期状態に戻る。
//   ・シーンをまたいで残したいデータが増えたら、ここにメンバを追加する。
//   ・ティックと判定（TickManager / CountJudgeMock）はここに置かない。
//     ActionScene に入るたびに最初からやり直す設計のため。

// ======================================================================

class StageSession
{
public:
    explicit StageSession(int stageIndex);

    int stageIndex;

    // ステージの配置（足場・ゴール・スター・色付きオブジェクト）
    StageGrid stageGrid;

    // パズル盤面とブロックの配置
    PlacementSimulator simulator;

    // セーブデータ
    SaveData saveData;

    // スターの取得状況
    bool stageStarCollected = false;  // スター1：ステージ内のスター
    bool clearStarCollected = false;  // スター2：ゴール到達
    bool tickStarCollected = false;   // スター3：ティック周回数

    // 取得済みスターの数（0〜3）
    int CollectedStarCount() const;

    // 現在のスター状況をセーブする
    void SaveProgress();
};