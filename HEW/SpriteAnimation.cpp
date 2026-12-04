#include "SpriteAnimation.h"

SpriteAnimation::SpriteAnimation(ComPtr<ID3D11ShaderResourceView>texture, int cols, int rows, int waitFrame, bool isLoop)
{
	Setup(texture, cols, rows, waitFrame, isLoop);
}

void SpriteAnimation::Setup(ComPtr<ID3D11ShaderResourceView> texture,int cols,int rows,int waitFrame,bool isLoop )
{
	m_texture = texture;
	m_cols = (cols > 0) ? cols : 1;
	m_rows = (rows > 0) ? rows : 1;
	m_waitFrame = (waitFrame > 0) ? waitFrame : 1;
	m_isLoop = isLoop;

	m_startIndex = 0;
	m_endIndex = (cols * m_rows) - 1;
	Reset();
}

void SpriteAnimation::SetRange(int startIndex, int endIndex, int waitFrame, bool isLoop)
{
	int maxIndex = (m_cols * m_rows) - 1;
	if (startIndex < 0)startIndex = 0;
	if (endIndex > maxIndex)endIndex = maxIndex;
	if (startIndex > endIndex)startIndex = endIndex;

	//‚·‚Å‚É“¯‚¶”ÍˆÍ“à‚ÅÄ¶’†‚È‚ç‚»‚Ì‚Ü‚ÜÄ¶
	if (m_startIndex == startIndex && m_endIndex == endIndex && m_isLoop == isLoop)
	{
		if (waitFrame > 0)m_waitFrame = waitFrame;
		return;
	}

	m_startIndex = startIndex;
	m_endIndex = endIndex;
	if (waitFrame > 0)m_waitFrame = waitFrame;
	m_isLoop = isLoop;
	Reset();
}

void SpriteAnimation::Update()
{
	if (!m_texture || m_isFinished)return;

	m_timer++;
	if (m_timer >= m_waitFrame)
	{
		m_timer = 0;
		m_currentIndex++;

		if (m_currentIndex>= m_endIndex)
		{
			if (m_isLoop)
			{
				m_currentIndex = m_startIndex;
			}
			else
			{
				m_currentIndex = m_endIndex;
				m_isFinished = true;
			}
		}
	}
}

void SpriteAnimation::Draw(float x, float y, float w, float h, bool flipX, const ColorF& color)const
{
	DrawIndex(x, y, w, h, m_currentIndex, flipX, color);
}

void SpriteAnimation::DrawIndex(float x, float y, float w, float h, int index, bool flipX, const ColorF& color)const
{
	if (!m_texture)return;

	int maxIndex = (m_cols * m_rows) - 1;
	if (index < 0)index = 0;
	if (index > maxIndex)index = maxIndex;

	int col = index % m_cols;
	int row = index / m_cols;

	float frameW = 1.0f / static_cast<float>(m_cols);
	float frameH = 1.0f / static_cast<float>(m_rows);

	float u0 = col * frameW;
	float u1 = u0 + frameW;
	float v0 = row * frameH;
	float v1 = v0 + frameH;

	if (flipX)
	{
		float temp = u0;
		u0 = u1;
		u1 = temp;
	}

	Graphics::DrawImageUV(x, y, w, h, m_texture, u0, v0, u1, v1, color);
}

void SpriteAnimation::Reset()
{
	m_currentIndex = m_startIndex;
	m_timer = 0;
	m_isFinished = false;
}