#include "Player.h"
#include "Input.h"
#include <cmath>
#include <windows.h> // VK_ などの定数や GetAsyncKeyState に必要

Player::Player()
	: m_x(0.0f), m_y(0.0f)
	, m_width(100.0f), m_height(100.0f)
	, m_previousX(0.0f), m_previousY(0.0f)
	, m_velocityY(0.0f)
	, m_moveSpeed(14.0f)
	, m_jumpPower(12.0f)
	, m_gravity(0.8f)
	, m_isGrounded(false)
	, m_isDead(false)
	, m_spaceWasPressed(false)
{
}

Player::~Player()
{
}

void Player::Init(ComPtr<ID3D11ShaderResourceView> texture)
{
	m_texture = texture;
	m_x = 640.0f - 50.0f;
	m_width = 100.0f;
	m_height = 100.0f;
    m_y = 650.0f - m_height;

	m_velocityY = 0.0f;
	m_isGrounded = true;  // 最初から地面に立っている状態にする
	m_isDead = false;
	m_spaceWasPressed = false;
}

void Player::Update(float screenWidth, float screenHeight, const std::vector<Solid>& solids)
{
	m_previousX = m_x;
	m_previousY = m_y;

	if (m_isDead) return;

	// 左右移動（Aキー / Dキー、または矢印キー）
	float moveX = 0.0f;
	if ((GetAsyncKeyState('A') & 0x8000) || (GetAsyncKeyState(VK_LEFT) & 0x8000))
	{
		moveX -= m_moveSpeed;
	}
	if ((GetAsyncKeyState('D') & 0x8000) || (GetAsyncKeyState(VK_RIGHT) & 0x8000))
	{
		moveX += m_moveSpeed;
	}
	m_x += moveX;

	// 足場の横にぶつかったら止まる。
	ResolveHorizontal(moveX, solids);

	// 画面外判定
	if (m_x < 0.0f) m_x = 0.0f;
	if (m_x > screenWidth - m_width) m_x = screenWidth - m_width;

	// ジャンプ（スペースキー）
	bool spaceNow = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
	if (spaceNow && !m_spaceWasPressed && m_isGrounded)
	{
		m_velocityY = m_jumpPower;
		m_isGrounded = false;
	}
	m_spaceWasPressed = spaceNow;

	UpdateGravity(screenWidth, screenHeight, solids);
}

void Player::UpdateGravity(float screenWidth, float screenHeight, const std::vector<Solid>& solids)
{
	if (m_isDead) return;

	m_previousY = m_y;

	const float platformY = 650.0f;   // 地面の高さ

	// 立っている間も、足元に地面か足場があるか毎フレーム確認する。
	// 足場が消えたら、そのまま落ちる。
	if (m_isGrounded && !HasSupport(platformY, solids))
	{
		m_isGrounded = false;
	}

	if (!m_isGrounded)
	{
		const float previousFootY = m_previousY + m_height;

		m_velocityY -= m_gravity;
		m_y -= m_velocityY;

		// 足場との当たり判定（上から乗る／下から頭をぶつける）。
		for (size_t i = 0; i < solids.size(); ++i)
		{
			const Solid& s = solids[i];

			if (!OverlapsSolid(s))
			{
				continue;
			}

			if (previousFootY <= s.y + 1.0f)
			{
				// 上から落ちてきた：足場の上に乗る。
				m_y = s.y - m_height;
				m_velocityY = 0.0f;
				m_isGrounded = true;
			}
			else if (m_previousY >= s.y + s.h - 1.0f)
			{
				// 下から飛び上がった：頭をぶつける。
				m_y = s.y + s.h;
				if (m_velocityY > 0.0f)
				{
					m_velocityY = 0.0f;
				}
			}
		}

		// 地面
		if (!m_isGrounded)
		{
			const float footY = m_y + m_height;

			if (m_velocityY <= 0.0f &&
				previousFootY <= platformY &&
				footY >= platformY)
			{
				m_y = platformY - m_height;
				m_velocityY = 0.0f;
				m_isGrounded = true;
			}
			else if (m_y >= screenHeight - m_height)
			{
				m_y = screenHeight - m_height;
				m_velocityY = 0.0f;
				m_isGrounded = true;
			}
		}
	}

	// 足場が自分の位置に出現した場合は、いちばん近い向きへ押し出す。
	PushOutOfSolids(platformY, solids);
}

bool Player::OverlapsSolid(const Solid& s) const
{
	return m_x < s.x + s.w &&
		m_x + m_width > s.x &&
		m_y < s.y + s.h &&
		m_y + m_height > s.y;
}

bool Player::HasSupport(float groundY, const std::vector<Solid>& solids) const
{
	const float footY = m_y + m_height;

	// 地面の上
	if (footY >= groundY - 0.5f)
	{
		return true;
	}

	// 足場の上
	for (size_t i = 0; i < solids.size(); ++i)
	{
		const Solid& s = solids[i];

		const bool overlapsX =
			m_x < s.x + s.w &&
			m_x + m_width > s.x;

		if (overlapsX && std::fabs(footY - s.y) <= 0.5f)
		{
			return true;
		}
	}

	return false;
}

void Player::ResolveHorizontal(float moveX, const std::vector<Solid>& solids)
{
	if (moveX == 0.0f)
	{
		return;
	}

	for (size_t i = 0; i < solids.size(); ++i)
	{
		const Solid& s = solids[i];

		if (!OverlapsSolid(s))
		{
			continue;
		}

		if (moveX > 0.0f)
		{
			m_x = s.x - m_width;   // 右へ進んでいた：足場の左側で止まる。
		}
		else
		{
			m_x = s.x + s.w;       // 左へ進んでいた：足場の右側で止まる。
		}
	}
}

void Player::PushOutOfSolids(float groundY, const std::vector<Solid>& solids)
{
	// 足場が自分の位置に出現した場合に、押し出して重なりをなくす。
	for (int pass = 0; pass < 4; ++pass)
	{
		bool pushed = false;

		for (size_t i = 0; i < solids.size(); ++i)
		{
			const Solid& s = solids[i];

			if (!OverlapsSolid(s))
			{
				continue;
			}

			// 各方向へ出るのに必要な移動量
			const float up = (m_y + m_height) - s.y;
			float down = (s.y + s.h) - m_y;
			const float left = (m_x + m_width) - s.x;
			const float right = (s.x + s.w) - m_x;

			// 地面より下へは押し出さない。
			if (s.y + s.h + m_height > groundY + 0.5f)
			{
				down = 1.0e9f;
			}

			// いちばん移動が少ない方向を選ぶ（同じなら上を優先）。
			float best = up;
			int direction = 0;

			if (down < best) { best = down; direction = 1; }
			if (left < best) { best = left; direction = 2; }
			if (right < best) { best = right; direction = 3; }

			if (direction == 0)
			{
				m_y = s.y - m_height;
				m_velocityY = 0.0f;
				m_isGrounded = true;
			}
			else if (direction == 1)
			{
				m_y = s.y + s.h;
				if (m_velocityY > 0.0f)
				{
					m_velocityY = 0.0f;
				}
			}
			else if (direction == 2)
			{
				m_x = s.x - m_width;
			}
			else
			{
				m_x = s.x + s.w;
			}

			pushed = true;
		}

		if (!pushed)
		{
			break;
		}
	}
}

void Player::Draw(float cameraX, float cameraY)
{
	if (m_texture.Get() != nullptr)
	{
      Graphics::DrawImage(
			m_x - cameraX,
			m_y - cameraY,
			m_width,
			m_height,
			m_texture,
			Color::White);
	}
}

void Player::Uninit()
{
	m_texture.Reset();
}