#include "SettingManager.h"
#include <algorithm>

SettingManager& SettingManager::GetInstance()
{
	//この時点でメモリが確保されてアプリ終了まで残る
	static SettingManager instance;
	return instance;
}

void SettingManager::ToggleChargeShootType()
{
	//離して撃つ ⇔ もう一度押して撃つ を入れ替える
	if (m_chargeShootType == ChargeShootType::Release)
	{
		m_chargeShootType = ChargeShootType::PressAgain;
	}
	else
	{
		m_chargeShootType = ChargeShootType::Release;
	}
}

void SettingManager::SetSEVolumeLevel(int level)
{
	m_seVolumeLevel = std::clamp(level, 0, max_volume_level);
}

void SettingManager::SetBGMVolumeLevel(int level)
{
	m_bgmVolumeLevel = std::clamp(level, 0, max_volume_level);
}

float SettingManager::GetSEVolumeRate() const
{
	return static_cast<float>(m_seVolumeLevel) / static_cast<float>(max_volume_level);
}

float SettingManager::GetBGMVolumeRate() const
{
	return static_cast<float>(m_bgmVolumeLevel) / static_cast<float>(max_volume_level);
}
