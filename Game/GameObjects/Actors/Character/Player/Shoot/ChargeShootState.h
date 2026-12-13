#pragma once
#include "IShootState.h"
#include "Utility/Vector3.h"

class Player;
class BulletManager;
class TargetManager;
class SoundManager;
class ChargeShootState : public IShootState
{
public:
	ChargeShootState(const std::weak_ptr<Player> pPlayer,
		std::weak_ptr<BulletManager> pBulletManager,
		std::weak_ptr<SoundManager> pSoundManager,
		std::weak_ptr<TargetManager> pTargetManager);
	~ChargeShootState();

	void Exit() override;
	void Update() override;
	void Enter() override;

private:
	//溜めきる前に離した時の通常弾を撃つ
	void FireNormalBullet();
	//撃つボタンを離したとき
	void OnReleaseShootButton();

	void ChangeNormalState();

private:
	//チャージしている時間
	int m_chargeFrame = 0;
	//チャージ中のプレイエフェクト
	int m_chargingPlayEffectH = -1;
	//エフェクトの大きさを変更するため保持しておく
	Vector3 m_effectScale;
	//エフェクトをChargeReadyStateに引き継いだか(trueならExitで止めない)
	bool m_isEffectHandedOver = false;
};

