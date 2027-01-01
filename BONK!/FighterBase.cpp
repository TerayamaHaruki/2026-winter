#include "FighterBase.h"

namespace
{
	constexpr int kPushFrames = 6; // 押し戻しにかけるフレーム数
}

FighterBase::FighterBase():
    hp(100),
	m_x(0.0f),
	m_y(0.0f),
	m_vx(0.0f),
	m_gravity(0.5f),
	m_vy(0.0f),
	m_width(0.0f),
	m_height(0.0f),
	m_ForwardSpeed(5.0f),
	m_BackSpeed(3.0f),
	m_Jump(-60.0f),
	m_jumpDir(0),
	m_air(false),
	m_isGuarding(false),
	m_pushSpeed(0.0f),
	m_pushFrames(0),
	m_attackGuardStun(0),
	m_guardStun(0),
	m_isFacingRight(true),
	m_color(0),
	m_prefix("p1_"),
	m_isCrouching(false),
	m_isDown(false),
	m_downFrame(0),
	m_isKnockback(false),
	m_isAttacking(false),
	m_attackFrame(0),
	m_attackHit(false),
	m_isStrongAttack(false),
	m_attackActiveStart(5),
	m_attackActiveEnd(8),
	m_attackTotal(20),
	m_attackDamage(5),
	m_attackW(40.0f),
	m_attackH(30.0f),
	m_attackOffsetY(20.0f),
	m_attackPushBack(0.0f),
	m_attackKnockdown(false),
	m_attackLaunch(false)
{
}

FighterBase::~FighterBase()
{
}

void FighterBase::SetInputPrefix(const std::string& prefix)
{
	m_prefix = prefix;
}

void FighterBase::SetPosition(float x, bool isFacingRight)
{
	m_x = x;
	m_isFacingRight = isFacingRight;
}

void FighterBase::SetColor(int color)
{
	m_color = color;
}

void FighterBase::FaceTo(float targetX)
{
	// 空中や攻撃中は向きを変えない
	if (m_air == true || m_isAttacking == true)
	{
		return;
	}

	if (targetX > m_x)
	{
		m_isFacingRight = true;
	}
	else
	{
		m_isFacingRight = false;
	}
}

float FighterBase::GetX() const
{
	return m_x;
}

int FighterBase::GetHp() const
{
	return hp;
}

bool FighterBase::IsGuarding() const
{
	return m_isGuarding;
}

float FighterBase::GetAttackPushBack() const
{
	return m_attackPushBack;
}

void FighterBase::StartPushBack(float distance, float dir)
{
	m_pushFrames = kPushFrames;
	m_pushSpeed = dir * distance / kPushFrames;
}

int FighterBase::GetAttackGuardStun() const
{
	return m_attackGuardStun;
}

void FighterBase::StartGuardStun(int frames)
{
	m_guardStun = frames;
}

bool FighterBase::IsDown() const
{
	return m_isDown;
}

bool FighterBase::GetAttackKnockdown() const
{
	return m_attackKnockdown;
}

bool FighterBase::GetAttackLaunch() const
{
	return m_attackLaunch;
}

void FighterBase::StartDown(float dir)
{
	if (m_air == true)
	{
		return; // 空中の相手は、今はダウンさせない
	}
	m_isDown = true;
	m_downFrame = 0;

	// やっていたことを、全部やめる
	m_isAttacking = false;
	m_isCrouching = false;
	m_isGuarding = false;
	m_guardStun = 0;

	// 後ろへ飛ばされる(押し戻しの仕組みを使う)
	StartPushBack(40.0f, dir);
}

void FighterBase::StartLaunch(float dir)
{
	// すでに空中なら浮かせない
	if (m_air == true || m_isDown == true)
	{
		return;
	}

	// 空中状態にする
	m_air = true;

	// 上方向と横方向に速度を与える
	m_vy = -12.0f;
	m_vx = dir * 5.0f;

	// ジャンプ移動との区別
	m_jumpDir = 0;

	// 攻撃やガードを解除
	m_isAttacking = false;
	m_isCrouching = false;
	m_isGuarding = false;
	m_guardStun = 0;
}

void FighterBase::TakeDamage(int damage)
{
	hp -= damage;
	if (hp < 0)
	{
		hp = 0;
	}
}

void FighterBase::GetBodyBox(float& left, float& top, float& right, float& bottom) const
{
	left = m_x;
	top = m_y;
	right = m_x + m_width;
	bottom = m_y + m_height;
}

bool FighterBase::IsAttackActive() const
{
	if (m_isAttacking == false)
	{
		return false;
	}
	if (m_attackFrame < m_attackActiveStart)
	{
		return false;
	}
	if (m_attackFrame >= m_attackActiveEnd)
	{
		return false;
	}
	return true;
}

void FighterBase::CalcAttackBox(float& left, float& top, float& right, float& bottom) const
{
	if (m_isFacingRight == true)
	{
		// 右向きなら体の右側に出す
		left = m_x + m_width;
		right = left + m_attackW;
	}
	else
	{
		// 左向きなら体の左側に出す
		right = m_x;
		left = right - m_attackW;
	}
	top = m_y + m_attackOffsetY;
	bottom = top + m_attackH;
}

bool FighterBase::GetAttackBox(float& left, float& top, float& right, float& bottom) const
{
	// 判定が出ていない、またはもう当たった攻撃は判定なし
	if (IsAttackActive() == false || m_attackHit == true)
	{
		return false;
	}
	CalcAttackBox(left, top, right, bottom);
	return true;
}

int FighterBase::GetAttackDamage() const
{
	return m_attackDamage;
}

void FighterBase::SetAttackHit()
{
	m_attackHit = true;
}
