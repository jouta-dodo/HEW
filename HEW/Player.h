#pragma once
#include <vector>
#include "Graphics.h"

class Player
{
public:
	Player();
	~Player();

	void Init(ComPtr<ID3D11ShaderResourceView> texture);

	// 当たり判定になる足場（左上の座標とサイズ。ワールド座標）。
	struct Solid
	{
		float x, y, w, h;
	};

	// solids に足場を渡すと、その上に乗れる。渡さなければ地面だけ。
	void Update(float screenWidth, float screenHeight,
		const std::vector<Solid>& solids = std::vector<Solid>());
	void UpdateGravity(float screenWidth, float screenHeight,
		const std::vector<Solid>& solids = std::vector<Solid>());

    void Draw(float cameraX = 0.0f, float cameraY = 0.0f);
	void Uninit();

	// ゲッター・セッター
	float GetX() const { return m_x; }
	float GetY() const { return m_y; }
	void SetPos(float x, float y) { m_x = x; m_y = y; }

	float GetWidth() const { return m_width; }
	float GetHeight() const { return m_height; }
	void SetSize(float w, float h) { m_width = w; m_height = h; }

	float GetVelocityY() const { return m_velocityY; }
	void SetVelocityY(float vy) { m_velocityY = vy; }

	bool IsGrounded() const { return m_isGrounded; }
	void SetGrounded(bool grounded) { m_isGrounded = grounded; }

	bool IsDead() const { return m_isDead; }
	void SetDead(bool dead) { m_isDead = dead; }

private:
	float m_x, m_y;          // 座標
	float m_width, m_height; // サイズ
	float m_previousX, m_previousY; // 前フレームの座標

	float m_velocityY;       // 縦方向の速度
	float m_moveSpeed;       // 移動速度
	float m_jumpPower;       // ジャンプ力
	float m_gravity;         // 重力

	bool m_isGrounded;       // 接地フラグ
	bool m_isDead;           // 死亡フラグ
	bool m_spaceWasPressed;  // スペースキー入力保持

	// 足場との当たり判定の補助。
	bool OverlapsSolid(const Solid& s) const;
	bool HasSupport(float groundY, const std::vector<Solid>& solids) const;
	void ResolveHorizontal(float moveX, const std::vector<Solid>& solids);
	void PushOutOfSolids(float groundY, const std::vector<Solid>& solids);
	

	ComPtr<ID3D11ShaderResourceView> m_texture; // プレイヤー用テクスチャ
};