#pragma once

#include "StageGrid.h"
#include "PlacementSimulator.h"
#include "SaveData.h"
#include "CSVLoad.h"
#include <string>

// ======================================================================
// StageSettings：ステージごとの 設定.csv の内容。
//
// 設定.csv の書き方（「#」で始まる行はコメント）:
//   ティック間隔(秒),0.6
//   スター3の条件,周回数以内      ← 「周回数以内」か「ブロック数以内」
//   スター3の値,5
// 書いていない項目は、下の初期値のまま使われる。
// ======================================================================
struct StageSettings
{
    // スター3の条件の種類
    enum class Star3Type
    {
        TickLoops,   // 周回数以内：ティック star3Value 周以内にゴール
        BlockCount   // ブロック数以内：置いたブロックが star3Value 個以下でゴール
    };

    float tickInterval = 0.6f;               // 1列進むまでの秒数
    Star3Type star3Type = Star3Type::TickLoops;
    int star3Value = 5;
};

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
// ステージごとのファイル（stageIndex 0 → stages\stage01、32 → stages\stage33）:
//   stages\stageXX\地形.csv     … アクション画面の配置   → stageGrid
//   stages\stageXX\ブロック.csv … 使えるブロック（最大6個）→ blockData / simulator
//   stages\stageXX\盤面.csv     … 盤面の壁と変色ギミック → simulator
//   stages\stageXX\設定.csv     … ティック間隔やスター3の条件 → settings
//   読めなかったファイルは、assets の共通ファイルや既定値で代わりに動く
//   （コンソールに「読み込めませんでした」と表示される）。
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

    // ブロック.csv の中身（パズル画面右下の一覧表示 BlockOperation にも渡す）
    CSVLoad blockData;

    // 設定.csv の中身（ティック間隔、スター3の条件）
    StageSettings settings;

    // ステージのフォルダ（例：L"stages\\stage01\\"）。番号は1始まり。
    static std::wstring GetStageFolder(int stageIndex);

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