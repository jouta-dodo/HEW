#pragma once
#include"Graphics.h"
class SpriteAnimation
{
public:
	// コンストラクタ
	//cols:横のコマ数/reows:縦の行数/waitFrame:何フレームで次のコマに進むか
	SpriteAnimation(ComPtr<ID3D11ShaderResourceView>texture = nullptr,
		int cols = 1,
		int rows = 1,
		int waitFrame = 10,
		bool isLoop=true
		);

	//シートの分割設定
	void Setup(ComPtr<ID3D11ShaderResourceView>texture, int cols, int rows, int waitFrame = 10, bool isLoop = true);

	//アニメーションで再生する番号の範囲を指定
	void SetRange(int startIndex, int endIndex, int waitFrame = -1, bool isLoop = true);

	//更新処理
	void Update();

	//現在のアニメーション番号
	void Draw(float x, float y, float w, float h, bool flipX = false, const ColorF& color = Color::White) const;

	//好きな番号を直接指定して描画する
	void DrawIndex(float x, float y, float w, float h,int index, bool flipX = false, const ColorF& color = Color::White)const;

	//モーションの切り替え(例: 0=待機,1=歩き)
	void SetRow(int row);

	//最初から再生し直す
	void Reset();

	//今何番目を表示しているか
	int GetCurrentIndex()const { return m_currentIndex; }

	//ループしないアニメが終わったかどうか
	bool IsFinished() const { return m_isFinished; }
private:
	ComPtr<ID3D11ShaderResourceView> m_texture;
	int m_cols = 1; //横の分割数
	int m_rows = 1; //縦の分割数
	int m_waitFrame = 10; //切り替え速度
	bool m_isLoop = true; //ループするかどうか

	int m_startIndex = 0; //再生化しの番号
	int m_endIndex = 0; //再生終了の番号
	int m_currentIndex = 0; //今の番号
	int m_timer = 0; //経過フレーム
	bool m_isFinished=false;
};

