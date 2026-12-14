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