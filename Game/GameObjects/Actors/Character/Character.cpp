#include "Character.h"
#include "Game/GameObjects/Camera/CameraBase.h"
#include "Main/Application.h"

namespace
{
	//何フレームかけて赤くするか
	constexpr int red_frame_max = 30;
}

Character::Character(ResourceLoader::ModelID modelID,
		std::weak_ptr<CameraBase> camera,
		int maxHealth) :
	Actor(modelID, camera),
	m_health(maxHealth),
	m_attackPower(1.0f),
	m_maxHealth(maxHealth)

{
}

Character::~Character()
{
	//処理なし
}

void Character::Update()
{
	//位置の更新
	//タイムスケールの対象かどうかで進む速度を変える
	float timeScale = Application::GetInstance().GetTimeScale();
	if (IsAffectedByTimeScale())
	{
		m_pos += m_velocity * timeScale;
	}
	else
	{
		m_pos.x += m_velocity.x;
		m_pos.y += m_velocity.y;
		m_pos.z += m_velocity.z * timeScale;
	}
}

int Character::GetMaxHealth() const
{
	return m_maxHealth;
}

bool Character::IsTakingDamageFrom(const DamageSource& source) const
{
	//setの中に同じ値があるかを探す
	//みつからなければend()を返す
	return m_damageSources.find(source) != m_damageSources.end();
}

void Character::StartTakingDamage(const DamageSource& source)
{
	//setに追加する
	m_damageSources.insert(source);
}

void Character::OnLeaveDamaging(const DamageSource& source)
{
	//setから削除する
	m_damageSources.erase(source);
}

void Character::StartDamageEffect()
{
	//赤くし始めるので、赤くなってからのフレームを1にする
	m_redFrame = 1;
}

void Character::UpdateDamageEffColor()
{
	//フレームを更新して滑らかに赤くなるようにする
	m_redFrame++;
	//赤くなってる割合を計算
	float redAmountRate = static_cast<float>(m_redFrame) / red_frame_max;
	//0~1の範囲に収める
	m_pCBufferDamageData->redAmount = std::clamp(
		1.0f - redAmountRate, 0.0f, 1.0f);
}


