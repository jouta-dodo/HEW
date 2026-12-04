#include "Game.h"
#include "Input.h"
#include "Scene.h"
#include "TitleScene.h"
#include <iostream>
#include"SpriteAnimation.h"

// パズル・判定モジュールおよび設定のインクルード
// ==========================================
#include "BlockData.h"
#include "PlacementSimulator.h"
#include "CountJudgeMock.h"
#include "PuzzleConstants.h" //統合した定数ファイル

using namespace std;

//=================================================================================
//使い方★
//namespace Gameの中で必ず書く
// 前のやつと同じようにInit(初期化),Update(更新),Draw(描画)の三種の神器を使います
//例 タイトルシーン
//class TitleScene:public IScene
//{
//void Init()override<-これ絶対書いてね
//	{
//		std::cout<<"おなかすいた";
//	}
//void Update()override
//	{
//		
//	}
//void Draw()override
//	{
//
//	}
//上みたいな感じね
//大元のゲームシーンは三種の神器直接使えばオッケー
//========================================================================================

//================================================
//レイヤー管理機能の使い方
//
// Game::Drawに書きます
// 
//LayerManager::Add(Layer::Player,[&]()
//{
//	Graphics::DrawRect()300.0f,200.0f,100.0f,100.0f,Colo::Red);
//});
//上みたいな感じで今まで書いてたのにプラスで描く感じです
//レイヤーが奥の順にこっちは書かなくてもレイヤーで指定しているのが奥であれば問題ないです
//ここでレイヤーの位置を少し変えたい場合は
//LayerManager::Add(static_cast<int>(Layer::Player)+〇,[&]())
//上みたいな感じで書くとここでも変えれます
//大元のレイヤーに振り分ける数字はLayerManagerの一番上の行参照
// 
// これ絶対書く！
// LayerManager::DrawAll();
//=======================================================================================

namespace Game
{
	SpriteAnimation testAnim;

	enum class Cmd { Jump, MoveLeft, MoveRight };
	ComPtr<ID3D11ShaderResourceView> texPlayer;
	ComPtr<ID3D11ShaderResourceView> texWhite; //白の正方形画像 名前は　siroiro.png

	float playerX = 640.0f - 50.0f;
	float playerY = 360.0f - 50.0f;

	bool IsOverlapping(
		float x1,
		float y1,
		float width1,
		float height1,
		float x2,
		float y2,
		float width2,
		float height2)
	{
		return x1 < x2 + width2 &&
			x1 + width1 > x2 &&
			y1 < y2 + height2 &&
			y1 + height1 > y2;
	}

	// ==========================================
	// パズル・判定システムのインスタンスと変数
	// ==========================================
	GamePhase currentPhase = GamePhase::Setup;
	PlacementSimulator simulator;
	CountJudgeMock judgeSystem;
	int currentTick = 1;

	// ティック自動進行用のタイマー（1.5秒ごとに次の列へ）
	float tickTimer = 0.0f;
	const float tickInterval = 1.5f;

	// 画面のチカチカを防ぐための「描画更新フラグ」
	bool needsRedraw = true;

	// スペースキーの連続入力を防ぐための判定フラグ
	bool isSpacePressedLastFrame = false;

	// 星の収集状況
	bool stageStarCollected = false;
	bool puzzleStarCollected = false;

	void DrawDigit(int digit, float x, float y, float size, const ColorF& color)
	{
		//スターの数を表示するための７セグメント表示の描画関数 trueの線だけを描画する
		// 線の番号: 0=上、1=右上、2=右下、3=下、4=左下、5=左上、6=中央
		static const bool segments[10][7] = {
			{ true, true, true, true, true, true, false },
			{ false, true, true, false, false, false, false },
			{ true, true, false, true, true, false, true },
			{ true, true, true, true, false, false, true },
			{ false, true, true, false, false, true, true },
			{ true, false, true, true, false, true, true },
			{ true, false, true, true, true, true, true },
			{ true, true, true, false, false, false, false },
			{ true, true, true, true, true, true, true },
			{ true, true, true, true, false, true, true }
		};

		// 0〜9以外の数字は描画しない
		if (digit < 0 || digit > 9) return;

		// 数字の線の太さ・長さ・中央位置を計算
		float thickness = size * 0.18f;
		float length = size;
		float half = size * 0.5f;

		// trueになっている線だけを四角形として描画
		if (segments[digit][0]) Graphics::DrawRect(x + thickness, y, length, thickness, color);
		if (segments[digit][1]) Graphics::DrawRect(x + length, y + thickness, thickness, half, color);
		if (segments[digit][2]) Graphics::DrawRect(x + length, y + half, thickness, half, color);
		if (segments[digit][3]) Graphics::DrawRect(x + thickness, y + size, length, thickness, color);
		if (segments[digit][4]) Graphics::DrawRect(x, y + half, thickness, half, color);
		if (segments[digit][5]) Graphics::DrawRect(x, y + thickness, thickness, half, color);
		if (segments[digit][6]) Graphics::DrawRect(x + thickness, y + half - thickness * 0.5f, length, thickness, color);
	}

	void DrawStarCount()
	{
		const int collectedCount = (stageStarCollected ? 1 : 0) + (puzzleStarCollected ? 1 : 0);
		const float x = 24.0f;
		const float y = 24.0f;
		const float digitSize = 28.0f;
		const ColorF countColor(255, 215, 0);

		DrawDigit(collectedCount, x, y, digitSize, countColor);
		Graphics::DrawRect(x + 54.0f, y + 13.0f, 24.0f, 4.0f, Color::White);
		DrawDigit(2, x + 84.0f, y, digitSize, Color::White);
	}

	void OnStageCleared()
	{
		if (puzzleStarCollected) return;

		if (simulator.CheckPuzzleStarCondition(
			PuzzleConstants::PuzzleStarTargetX,
			PuzzleConstants::PuzzleStarTargetY))
		{
			puzzleStarCollected = true;
			std::cout << "\n★ スター2を獲得しました！\n";
		}
	}

	//=======
	//初期化
	//=======
	void Init()
	{
		auto tex = Graphics::LoadTexture(L"assets\\sprite\\mayoi.jpg");

		if (tex.Get() == nullptr)
		{
			cout << "エラー:テスト用のスプライトシートの読み込み失敗";
			return;
		}
		cout << "ログ:スプライトシートの読み込み成功";




		Input::BindAction(Cmd::MoveLeft, { Key::Left, Key::A }, { Button::Left });
		Input::BindAction(Cmd::MoveRight, { Key::Right, Key::D }, { Button::Right });

		cout << "初期化完了\n";

		texPlayer = Graphics::LoadTexture(L"assets\\ui.png");
		texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");

		// 起動時のシーンをタイトルにする
		SceneManager::ChangeScene(new TitleScene());

		//=======================================================================
		//音の再生の使い方
		//
		//読み込み方
		// BGMの場合
		// Audio::Load(L"assets\\stage1.mp3",L"BgmStage1");
		// 
		// SEの場合
		// Audio::Load(L"assets\\jump.wav",L"SeJump");
		// このようにまず読み込むファイルのパスを入力してその音源の名前決めます
		// 
		// 呼び方
		// Audio::PlayBGM(L"BgmStage1");
		// BGMを呼ぶ場合はInitでこう書くと呼べます
		// 
		// SEを呼ぶ場合は
		// Audio::PlaySE(L"SeJump");
		// この書き方のやつをUpdateの使いたいところに書くと呼べます
		//=======================================================================

		//=============================================================================
		//スプライトアニメーションの使い方
		//
		//①
		//初期化(横4×縦2なら0~7番が自動で振られます)
		//playerAnim>Setup(tex,4,2,8,true);
		//
		//②使い方パターンA:番号を直接指定して描く(Update不要)
		//playerAnim.DrawIndex(100.0f,100.0f,64.0f,64.0f,0); 0番の絵を描く
		//playerAnim.DrawIndex(200.0f,100.0f,64.0f,64.0f,5); 5番の絵を描く
		//
		//③使い方パターンB:番号を指定してアニメーションをさせる(こっちはUpdateいるよ)
		//playerAnim.SetRange(0,3); 0~3番をループ
		//playerAnim.SetRange(4,7); 4~7番をループ
		//playerAnim.Update();
		//playerAnim.Draw(playerX,playerY,100.0f,100.0f,isLeft);
		//
		//ちょっとややこしいけど用途に分けて細かく作れます
		//=============================================================================
	}

	void Update()
	{

		//===========================================
		// スティックの使い方
		// 
		// まずスティックの傾きを取得する
		// 例
		// float stickX=Input::GetLeftStickX();
		// float stickY=Input::GetLeftStickY();
		// 
		// 傾き具合によっての移動速度を決める
		// player+=stickX*5.0f;
		// player-=stickY*5.0f;
		// 
		// 下のように書くと既存のキーと十字キーも併用できる
		// if(Input::IsHeld(Cmd::MoveLeft)) playerX-=5.0f;
		// if(Input::IsHeld(Cmd::MoveRight)) playerX+=5.0f;
		// ==========================================
		
		//===========================================
		//  パズル配置フェーズ
		// ==========================================
		if (currentPhase == GamePhase::Setup)
		{
			bool puzzleUpdated = false;

			// WASDまたは矢印キーでブロック/フォーカス単位の移動
			if (Input::IsKeyPressed(Key::W) || Input::IsKeyPressed(Key::Up)) {
				if (simulator.GetHeldIndex() != -1) simulator.MoveHeldBlock(0, -1);
				else simulator.MoveFocus(0, -1);
				puzzleUpdated = true;
			}
			if (Input::IsKeyPressed(Key::S) || Input::IsKeyPressed(Key::Down)) {
				if (simulator.GetHeldIndex() != -1) simulator.MoveHeldBlock(0, 1);
				else simulator.MoveFocus(0, 1);
				puzzleUpdated = true;
			}
			if (Input::IsKeyPressed(Key::A) || Input::IsKeyPressed(Key::Left)) {
				if (simulator.GetHeldIndex() != -1) simulator.MoveHeldBlock(-1, 0);
				else simulator.MoveFocus(-1, 0);
				puzzleUpdated = true;
			}
			if (Input::IsKeyPressed(Key::D) || Input::IsKeyPressed(Key::Right)) {
				if (simulator.GetHeldIndex() != -1) simulator.MoveHeldBlock(1, 0);
				else simulator.MoveFocus(1, 0);
				puzzleUpdated = true;
			}

			// スペースキーでブロックを掴む・置く
			bool isSpaceCurrent = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
			if (isSpaceCurrent && !isSpacePressedLastFrame) {
				simulator.ToggleGrab();
				puzzleUpdated = true;
			}
			isSpacePressedLastFrame = isSpaceCurrent;

			// リセットキー（Rキー）
			if ((GetAsyncKeyState('R') & 0x8000)) {
				simulator.ResetBlocks();
				puzzleUpdated = true;
			}

			// プレイ開始キー（Enterキーでアクション側に移行）
			if ((GetAsyncKeyState(VK_RETURN) & 0x8000)) {
				currentPhase = GamePhase::Playing;
				currentTick = 1;
				tickTimer = 0.0f;
				needsRedraw = true;
			}

			if (puzzleUpdated) {
				needsRedraw = true;
			}

			// 盤面データを判定システムに同期
			BlockCell currentGrid[GRID_WIDTH][GRID_HEIGHT];
			simulator.GetCurrentGridData(currentGrid);
			judgeSystem.SetCompletedGrid(currentGrid);
		}

		// ② アクション操作・ティック中 
		// ==========================================
		else if (currentPhase == GamePhase::Playing)
		{
			// メンバーが書いたプレイヤー移動処理
			if (Input::IsHeld(Cmd::MoveLeft)) {
				playerX -= 5.0f;
			}
			if (Input::IsHeld(Cmd::MoveRight)) {
				playerX += 5.0f;
			}

			// スピードを落としたタイマーで順番にループチェック
			tickTimer += 1.0f / 60.0f;
			if (tickTimer >= tickInterval) {
				tickTimer = 0.0f;
				currentTick++;
				if (currentTick > GRID_WIDTH) {
					currentTick = 1; // 1〜5列目を周回
				}
				needsRedraw = true;
			}

			// Qキーで配置フェーズに戻る
			if ((GetAsyncKeyState('Q') & 0x8000)) {
				currentPhase = GamePhase::Setup;
				needsRedraw = true;
			}

			if (!stageStarCollected &&
				IsOverlapping(
					playerX,
					playerY,
					100.0f,
					100.0f,
					PuzzleConstants::StageStarX,
					PuzzleConstants::StageStarY,
					PuzzleConstants::StageStarSize,
					PuzzleConstants::StageStarSize))
			{
				stageStarCollected = true;
				std::cout << "\n★ スター1を獲得しました！\n";
			}
		}

		SceneManager::Update();
	}

	void Draw()
	{
		SceneManager::Draw();
	}

}