#include "SettingManager.h"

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
