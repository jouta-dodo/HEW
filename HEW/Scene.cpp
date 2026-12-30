#include "Scene.h"
#include "Graphics.h"
#include "StageSelectScene.h"
#include "PuzzleScene.h"
#include "ActionScene.h"
#include <utility>
#include <cmath>

std::unique_ptr<IScene> SceneManager::s_currentScene = nullptr;
std::unique_ptr<IScene> SceneManager::s_nextScene = nullptr;
std::unique_ptr<IScene> SceneManager::s_pendingScene = nullptr;
SceneManager::TransitionState SceneManager::s_tState = SceneManager::TransitionState::None;
SceneManager::TransitionKind SceneManager::s_tKind = SceneManager::TransitionKind::Iris;
int SceneManager::s_tFrame = 0;
float SceneManager::s_outX = 640.0f;
float SceneManager::s_outY = 360.0f;
float SceneManager::s_inX = 640.0f;
float SceneManager::s_inY = 360.0f;

namespace
{
	//演出の長さ(フレーム数。60フレームで1秒)
	constexpr int IrisOutFrames = 36;   //円が閉じる
	constexpr int FadeOutFrames = 24;   //暗くなる
	constexpr int LoadingFrames = 24;   //真っ暗のまま待つ
	constexpr int IrisInFrames = 36;    //円が開く

	constexpr float ScreenW = 1280.0f;
	constexpr float ScreenH = 720.0f;
	constexpr float IrisMaxRadius = 1500.0f;  //画面の端まで届く大きさ
	constexpr float IrisStep = 8.0f;          //円の段差の大きさ(ドット絵風)

	//はじめと終わりをゆっくりにする動き(0～1)
	float EaseInOut(float t)
	{
		if (t < 0.0f) t = 0.0f;
		if (t > 1.0f) t = 1.0f;
		if (t < 0.5f)
		{
			return 2.0f * t * t;
		}
		const float u = 1.0f - t;
		return 1.0f - 2.0f * u * u;
	}

	//(cx,cy)を中心にした半径radiusの円の外側を、黒で塗りつぶす。
	//円は細い横線で作るので、段差のあるドット絵風の円になる。
	void DrawIris(float cx, float cy, float radius)
	{
		const ColorF black(0.0f, 0.0f, 0.0f, 1.0f);

		cx = std::floor(cx / IrisStep + 0.5f) * IrisStep;
		cy = std::floor(cy / IrisStep + 0.5f) * IrisStep;

		for (float y = 0.0f; y < ScreenH; y += IrisStep)
		{
			const float dy = (y + IrisStep * 0.5f) - cy;

			if (std::fabs(dy) >= radius)
			{
				Graphics::DrawRect(0.0f, y, ScreenW, IrisStep, black);
				continue;
			}

			float halfWidth = std::sqrt(radius * radius - dy * dy);
			halfWidth = std::floor(halfWidth / IrisStep) * IrisStep;

			float left = cx - halfWidth;
			float right = cx + halfWidth;
			if (left > ScreenW) left = ScreenW;
			if (right < 0.0f) right = 0.0f;

			if (left > 0.0f)
			{
				Graphics::DrawRect(0.0f, y, left, IrisStep, black);
			}
			if (right < ScreenW)
			{
				Graphics::DrawRect(right, y, ScreenW - right, IrisStep, black);
			}
		}
	}
}

void SceneManager::ChangeScene(IScene* nextScene)
{
	// 演出の最中の切り替えは受けつけない
	if (s_tState != TransitionState::None)
	{
		delete nextScene;
		return;
	}

	if (s_currentScene && nextScene)
	{
		IScene* cur = s_currentScene.get();

		const bool fromSelect = dynamic_cast<StageSelectScene*>(cur) != nullptr;
		const bool fromStage =
			dynamic_cast<PuzzleScene*>(cur) != nullptr ||
			dynamic_cast<ActionScene*>(cur) != nullptr;
		const bool toSelect = dynamic_cast<StageSelectScene*>(nextScene) != nullptr;
		const bool toPuzzle = dynamic_cast<PuzzleScene*>(nextScene) != nullptr;

		// ステージセレクト → パズル : 円が扉と猫に向かって閉じる
		// ステージ → ステージセレクト : 暗くなって、扉の前の猫から円が開く
		if ((fromSelect && toPuzzle) || (fromStage && toSelect))
		{
			s_tKind = (fromSelect && toPuzzle)
				? TransitionKind::Iris
				: TransitionKind::Fade;

			cur->GetTransitionFocus(s_outX, s_outY);

			s_pendingScene.reset(nextScene);
			s_tState = TransitionState::Out;
			s_tFrame = 0;
			return;
		}
	}

	// 予約するだけ。入れ替えと Init は次の Update で行う。
	s_nextScene.reset(nextScene);
}

bool SceneManager::IsTransitioning()
{
	return s_tState != TransitionState::None;
}

void SceneManager::UpdateTransition()
{
	++s_tFrame;

	switch (s_tState)
	{
	case TransitionState::Out:
	{
		const int outFrames =
			(s_tKind == TransitionKind::Iris) ? IrisOutFrames : FadeOutFrames;

		if (s_tFrame >= outFrames)
		{
			// 真っ暗になったので、ここで入れ替える
			s_currentScene = std::move(s_pendingScene);
			s_currentScene->Init();

			s_tState = TransitionState::Loading;
			s_tFrame = 0;
		}
		break;
	}

	case TransitionState::Loading:
		if (s_tFrame >= LoadingFrames)
		{
			s_currentScene->GetTransitionFocus(s_inX, s_inY);

			s_tState = TransitionState::In;
			s_tFrame = 0;
		}
		break;

	case TransitionState::In:
		if (s_tFrame >= IrisInFrames)
		{
			s_tState = TransitionState::None;
			s_tFrame = 0;
		}
		break;

	default:
		break;
	}
}

void SceneManager::Update()
{
	// 演出の最中は、シーンのUpdateを止める（操作できない）
	if (s_tState != TransitionState::None)
	{
		UpdateTransition();
		return;
	}

	if (s_nextScene)
	{
		s_currentScene = std::move(s_nextScene);
		s_currentScene->Init();
	}

	if (s_currentScene)
	{
		s_currentScene->Update();
	}
}

void SceneManager::Draw()
{
	// 真っ暗の待ち時間
	if (s_tState == TransitionState::Loading)
	{
		Graphics::DrawRect(0.0f, 0.0f, ScreenW, ScreenH,
			ColorF(0.0f, 0.0f, 0.0f, 1.0f));
		return;
	}

	if (s_currentScene)
	{
		s_currentScene->Draw();
	}

	if (s_tState == TransitionState::Out)
	{
		if (s_tKind == TransitionKind::Iris)
		{
			const float t = static_cast<float>(s_tFrame) / IrisOutFrames;
			DrawIris(s_outX, s_outY, IrisMaxRadius * (1.0f - EaseInOut(t)));
		}
		else
		{
			float t = static_cast<float>(s_tFrame) / FadeOutFrames;
			if (t > 1.0f) t = 1.0f;
			Graphics::DrawRect(0.0f, 0.0f, ScreenW, ScreenH,
				ColorF(0.0f, 0.0f, 0.0f, t));
		}
	}
	else if (s_tState == TransitionState::In)
	{
		const float t = static_cast<float>(s_tFrame) / IrisInFrames;
		DrawIris(s_inX, s_inY, IrisMaxRadius * EaseInOut(t));
	}
}
