#pragma once

#include "Graphics.h"
#include "BlockData.h"
#include "StageGrid.h"

// ======================================================================
// StageDraw：パズル画面とアクション画面で共通の描画関数
//
// 関数:
//   DrawStage        ... ゴール・地面・足場・スター・色付きオブジェクト
//                        （プレイヤーは含まない。各シーンで描く）
//   DrawColumnColors ... 各列のブロック色
//                        （パズル盤面の下の色バー／アクション画面上部の判定ブロック）
//   DrawDigit        ... 7セグメント風の数字（0〜9）
//   DrawStarCount    ... 左上の「取得数 / 3」
//   RectsOverlap     ... 2つの矩形が重なっているか
//
// 使い方:
//   ・ステージを等倍で描く（アクション画面）
//        StageDraw::StageView view;
//        view.cameraX = cameraX;
//        StageDraw::DrawStage(stageGrid, texWhite, starCollected, view, active);
//
//   ・ステージを縮小して描く（パズル画面のプレビュー用）
//        view.offsetX = 64.0f;   // 画面上の左上の位置
//        view.offsetY = 96.0f;
//        view.scale   = 0.45f;   // 倍率
//
//   ・色付きオブジェクトを光らせる色は、ActiveColors で渡す
//        StageDraw::ActiveColors active;
//        active.red = true;      // 赤のオブジェクトが光る
//      何も渡さなければ全部グレー（光らない）。
//
//   ・色バーの activeColumn
//        -1        → 全列を濃く描く（パズル画面）
//        0以上の値 → その列以外を薄く描く（アクション画面の現在のティック列）
//
// 注意:
//   ・scale は座標とサイズに効く。オブジェクトの枠線の太さも scale 倍になる。
//   ・色付きオブジェクトの色は、配列の順番ではなく StageGrid の種類(tile)で決まる。
// ======================================================================

namespace StageDraw
{
    // ステージを描く位置と倍率。
    // 通常表示は offset=0, scale=1 のまま。
    // パズル画面の左上プレビューにする時は、offset と scale を変えて呼ぶ。
    struct StageView
    {
        float offsetX = 0.0f;
        float offsetY = 0.0f;
        float scale = 1.0f;
        float cameraX = 0.0f;
        float worldWidth = 0.0f;   // 地面を描く幅。0なら PuzzleConstants::WorldWidth

        int world = 0;                                   // 世界の色（0=赤 1=青 ...）
        ComPtr<ID3D11ShaderResourceView> texPaints;      // 絵具の画像（空なら従来の黄色の四角）
    };

    // 判定中の色。true の色の色付きオブジェクトが光る。
    struct ActiveColors
    {
        bool red = false;
        bool blue = false;
        bool yellow = false;
        bool purple = false;
    };

    // 2つの矩形が重なっているか
    bool RectsOverlap(
        float x1, float y1, float w1, float h1,
        float x2, float y2, float w2, float h2);

    // 7セグメント風の数字（0〜9）
    void DrawDigit(
        int digit,
        float x,
        float y,
        float size,
        const ColorF& color);

    // 左上の「取得数 / 3」表示
    void DrawStarCount(int collectedCount);

// assets の Paints-Sheet.png : 17x17 が横に9枚
//   0=灰色(未取得) 1=赤 2=青 3=黄 4=紫 5=オレンジ 6=緑 7=黒 8=虹
// 世界 world : 0=赤 1=青 2=黄 3=緑 4=紫 5=オレンジ 6=裏ステージ(虹)

// ステージ番号(0始まり)から世界を求める。30以上は裏ステージ(6)。
    int WorldOfStage(int stageIndex);

    // 絵具を1つ描く。取得済みなら世界の色、未取得なら灰色。
    void DrawPaint(
        const ComPtr<ID3D11ShaderResourceView>& texPaints,
        int world,
        bool collected,
        float x,
        float y,
        float size);

    // 絵具を3つ横に並べて描く（スター1・2・3の順）
    void DrawPaintRow(
        const ComPtr<ID3D11ShaderResourceView>& texPaints,
        int world,
        bool star1,
        bool star2,
        bool star3,
        float x,
        float y,
        float size,
        float gap);

//扉と鍵のスプライト
// Gates-Sheet.png : 17x17 が横に8枚  0=赤 1=青 2=黄 3=紫 4=オレンジ 5=緑 6=黒 7=虹
// Lock-Sheet.png : 17x17 が横に2枚  0=鎖のかかった鍵 1=鎖がほどけた鍵

// 世界worldの扉を描く。world 6 は裏ステージnizi。darkがtrueなら黒い扉。
    void DrawGate(
        const ComPtr<ID3D11ShaderResourceView>& texGates,
        int world,
        bool dark,
        float x,
        float y,
        float size);

    // 鍵を描く。frame 0=鎖のかかった鍵、1=鎖がほどけた鍵
    void DrawLock(
        const ComPtr<ID3D11ShaderResourceView>& texLock,
        int frame,
        float x,
        float y,
        float size);
    
// 色ごとの世界をクリアすると、その色の部分が虹の扉に入る。全部そろうと虹の扉が完成する。
// Rainbow-Parts.png : 17x17 が横に6枚。世界の順（赤・青・黄・緑・紫・オレンジ）
// cleared[w] が true の世界の色を、黒い扉の上に重ねて描く。
    void DrawRainbowGate(
        const ComPtr<ID3D11ShaderResourceView>& texGates,
        const ComPtr<ID3D11ShaderResourceView>& texParts,
        const bool cleared[6],
        float x,
        float y,
        float size);

    // ステージ本体（ゴール・地面・足場・スター・色付きオブジェクト）。
    // プレイヤーは含まない。
    void DrawStage(
        const StageGrid& stage,
        const ComPtr<ID3D11ShaderResourceView>& texWhite,
        bool starCollected,
        const StageView& view,
        const ActiveColors& active);

    // 各列のブロック色（盤面下の色バー／アクション画面上部の判定ブロック）。
    // activeColumn に -1 を渡すと全列を濃く描く。
    // 0以上を渡すと、その列以外を薄く描く。
    void DrawColumnColors(
        const BlockCell grid[GRID_WIDTH][GRID_HEIGHT],
        const ComPtr<ID3D11ShaderResourceView>& tex,
        float startX,
        float startY,
        float boxWidth,
        float spacing,
        int activeColumn,
        float boxHeight = 0.0f,
        float rowGap = 2.0f);
}