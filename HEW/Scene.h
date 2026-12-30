#pragma once
#include<memory>

//===============================
//シーン管理にこれを継承して使う
//===============================
class IScene
{
public:
	virtual ~IScene() = default;

	//初期化(開始時一回)
	virtual void Init() = 0;

	//更新処理(毎フレーム)
	virtual void Update() = 0;

	//描画(毎フレーム)
	virtual void Draw() = 0;

	//遷移演出で円が開く位置(画面座標)。
	//必要なシーンだけ上書きする。標準は画面の中央。
	virtual void GetTransitionFocus(float& x, float& y) const
	{
		x = 640.0f;
		y = 360.0f;
	}
};


//=====================
//シーン切り替えるやつ
//=====================
class SceneManager
{
public:
	//シーン切り替え
	//ステージセレクトとステージの間は、自動で遷移演出が入る。
	//それ以外は、今までどおり次のUpdateで入れ替わる。
	static void ChangeScene(IScene* nextScene);

	static void Update();
	static void Draw();

	//遷移演出の最中か(この間はシーンのUpdateが止まる)
	static bool IsTransitioning();

private:
	enum class TransitionState { None, Out, Loading, In };
	enum class TransitionKind { Iris, Fade };

	static void UpdateTransition();

	static std::unique_ptr<IScene>s_currentScene;

	static std::unique_ptr<IScene> s_nextScene;//追加

	//遷移演出の状態
	static std::unique_ptr<IScene> s_pendingScene;
	static TransitionState s_tState;
	static TransitionKind s_tKind;
	static int s_tFrame;
	static float s_outX;
	static float s_outY;
	static float s_inX;
	static float s_inY;

	SceneManager() = delete;
};
