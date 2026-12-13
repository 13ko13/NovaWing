#include "IShootState.h"
#include "Utility/Vector3.h"
#include "Character/Player/Player.h"
#include "Manager/BulletManager.h"
#include "Manager/SoundManager.h"

namespace
{
	// チャージ弾の攻撃力
	constexpr int charge_bullet_attack_power = 100;
	// チャージ弾の速度
	constexpr float charge_bullet_speed = 50.0f;
	// チャージ弾の発射位置のオフセット
	const Vector3 charge_bullet_shoot_offset = Vector3(0.0f, 0.0f, 200.0f);
}

IShootState::IShootState(const std::weak_ptr<Player> pPlayer,
	std::weak_ptr<BulletManager> pBulletManager,
	std::weak_ptr<SoundManager> pSoundManager,
		std::weak_ptr<TargetManager> pTargetManager) :
	IPlayerState<IShootState>(pPlayer),
	m_pBulletManager(pBulletManager),
	m_pSoundManager(pSoundManager),
	m_pTargetManager(pTargetManager)
{

}

void IShootState::FireChargeBullet()
{
	// BulletManagerにチャージ弾発射を依頼する
	std::shared_ptr<BulletManager> pBulletManager = m_pBulletManager.lock(); // 一時的にshared_ptrに変換
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();						 // 一時的にshared_ptrに変換
	const Vector3 pos = pPlayer->GetPos() + charge_bullet_shoot_offset;				 //発射位置
	const Vector3 vel = -pPlayer->GetForward() * charge_bullet_speed;				 // 速度

	// プレイヤーからターゲットを受け取る
	std::weak_ptr<EnemyBase> pTarget = m_pPlayer.lock()->GetForcusTarget();

	pBulletManager->CreateBullet(
		BulletManager::BulletType::ChargeBullet,
		pos, vel, charge_bullet_attack_power, pPlayer->GetCamera(), pTarget);

	// チャージショット発射音を鳴らす
	m_pSoundManager.lock()->Play(SoundManager::SoundType::ChargeShoot);
}
