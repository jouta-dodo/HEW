#include "Game.h"
#include "Input.h"
#include "Scene.h"
#include "TitleScene.h"
#include <iostream>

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
//=================================================================================
namespace Game
{
	enum class Cmd { Jump, MoveLeft, MoveRight };
	ComPtr<ID3D11ShaderResourceView> texPlayer;
	ComPtr<ID3D11ShaderResourceView> texWhite; //白の正方形画像 名前は　siroiro.png

	//=======
	//初期化
	//=======
	void Init()
	{
		Input::BindAction(Cmd::MoveLeft, { Key::Left, Key::A }, { Button::Left });
		Input::BindAction(Cmd::MoveRight, { Key::Right, Key::D }, { Button::Right });

		cout << "初期化完了\n";

		texPlayer = Graphics::LoadTexture(L"assets\\ui.png");
		texWhite = Graphics::LoadTexture(L"assets\\siroiro.png");

		// 起動時のシーンをタイトルにする
		SceneManager::ChangeScene(new TitleScene());
	}

	void Update()
	{
		SceneManager::Update();
	}


	void Draw()
	{
		SceneManager::Draw();
	}

}