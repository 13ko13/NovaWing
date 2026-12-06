#include "BulletManager.h"
#include"Game/GameObjects/Bullet/PlayerBullet.h"
#include "Game/GameObjects/Bullet/EnemyBullet.h"
#include "Game/GameObjects/Bullet/ChargeBullet.h"
#include "Game/GameObjects/GameObject.h"
#include "Game/GameObjects/Actors/Character/Enemy/EnemyBase.h"
#include "Game/GameObjects/Camera/CameraBase.h"
#include "Game/GameObjects/Bullet/SpiralBullet.h"
#include "Game/GameObjects/Bullet/RocketBullet.h"

BulletManager::BulletManager(std::weak_ptr<EffectManager> pEffectManager,
	std::weak_ptr<SoundManager> pSoundManager) :
	m_pEffectManager(pEffectManager),
	m_pSoundManager(pSoundManager)
{
}

BulletManager::~BulletManager()
{
}

void BulletManager::Update()
{
	//死んだ弾は削除する
	m_pAllBullets.erase(
		std::remove_if(
			m_pAllBullets.begin(),
			m_pAllBullets.end(),
			[](const std::weak_ptr<BulletBase>& pBullet)
			{
				if (pBullet.lock() != nullptr)
				{
					return pBullet.lock()->IsDead();
				}
				return true;
			}),
			m_pAllBullets.end()
	);
}

void BulletManager::CreateBullet(const BulletType bulletType, const Vector3& pos,
	const Vector3& vel, const int attackPower, std::weak_ptr<CameraBase> pCamera,
		std::weak_ptr<EnemyBase> pTarget)
{
	switch (bulletType)
	{
	case BulletType::PlayerBullet://プレイヤーの弾
	{
		//インスタンスを作成
		std::shared_ptr<PlayerBullet> pBullet =
			std::make_shared<PlayerBullet>(pos, vel, attackPower, pCamera, m_pEffectManager);

		//初期化
		pBullet->Init();

		//それを配列に格納する
		m_pPlayerBullets.push_back(pBullet);
		m_pAllBullets.push_back(pBullet);

		break;
	}
	case BulletType::EnemyBullet://敵の弾
	{
		//敵の弾も同様に作成
		//インスタンスを作成
		std::shared_ptr<EnemyBullet> pBullet =
			std::make_shared<EnemyBullet>(
				pos, vel, attackPower, pCamera, pTarget.lock(), m_pEffectManager);

		//初期化
		pBullet->Init();

		//それを配列に格納する
		m_pEnemyBullets.push_back(pBullet);
		m_pAllBullets.push_back(pBullet);

		break;
	}
	case BulletType::ChargeBullet://プレイヤーのチャージ弾
	{
		//チャージ弾はターゲットを受け取る必要がある
		std::shared_ptr<ChargeBullet> pBullet =
			std::make_shared<ChargeBullet>(
				pos, vel, attackPower, pTarget, pCamera, m_pEffectManager, m_pSoundManager);

		///初期化
		pBullet->Init();

		//それを配列に格納する
		m_pChargeBullets.push_back(pBullet);
		m_pAllBullets.push_back(pBullet);
		break;
	}
	case BulletType::RocketBullet:
	{
		//ロケットに必要な情報を詰める
		RocketBullet::RocketBulletData data;
		data.attackPower = attackPower;
		data.pCamera = pCamera;
		data.pEffectManager = m_pEffectManager;
		data.pos = pos;
		data.vel = vel;
		data.pShooter = pTarget.lock();

		//インスタンスを作成
		std::shared_ptr<RocketBullet> pBullet =
			std::make_shared<RocketBullet>(data);

		//初期化
		pBullet->Init();

		//それを配列に格納する
		m_pEnemyBullets.push_back(pBullet);
		m_pAllBullets.push_back(pBullet);
		break;
	}
	}
}

void BulletManager::CreateReflectedBullet(const ReflectedBullet::ReflectBulletData& data)
{
	//インスタンスを作成
	//見た目は敵の弾のままだが、扱いはプレイヤー側の弾とする
	std::shared_ptr<ReflectedBullet> pBullet =
		std::make_shared<ReflectedBullet>(data, m_pEffectManager);

	//初期化
	pBullet->Init();

	//反射弾用の配列に格納
	m_pReflectedBullets.push_back(pBullet);
	m_pAllBullets.push_back(pBullet);
}

void BulletManager::CreateSpiralBullet(const Vector3& pos, const Vector3& vel, const int attackPower, std::weak_ptr<CameraBase> pCamera, float startAngle, std::weak_ptr<EnemyBase> pTarget)
{
	//回転する弾のデータをまとめる
	SpiralBullet::SpiralBulletData data;
	data.pos = pos;
	data.vel = vel;
	data.attackPower = attackPower;
	data.pCamera = pCamera;
	data.pShooter = pTarget;
	data.startAngle = startAngle;

	//インスタンスを作成
	std::shared_ptr<SpiralBullet> pBullet =
		std::make_shared<SpiralBullet>(data, m_pEffectManager);

	//初期化
	pBullet->Init();

	//それを配列に格納する
	m_pEnemyBullets.push_back(pBullet);
	m_pAllBullets.push_back(pBullet);
}
