#include "EnemyBase.h"
#include "Game/GameObjects/Actors/Character/Player/Player.h"
#include "CSVData/EnemyStatusData.h"
#include "Manager/SoundManager.h"
#include "Manager/EffectManager.h"

EnemyBase::EnemyBase(
	ResourceLoader::ModelID modelID,
	const GameContext& context) :
	Character(modelID, context, EnemyStatusData::FindByModelID(modelID).GetHp()),
	m_pPlayer(context.pPlayer),
	m_pBulletManager(context.pBulletManager),
	m_pSoundManager(context.pSoundManager),
	m_pEffectManager(context.pEffectManager)
{
	//modelIDをキーにデータを探して受け取る
	m_colRadius = EnemyStatusData::FindByModelID(modelID).GetColRadius();
	m_trueDeadFrame = EnemyStatusData::FindByModelID(modelID).GetTrueDeadFrame();
}

EnemyBase::~EnemyBase()
{
}

void EnemyBase::TakeDamage(int damage)
{
	//死亡待機中は死亡処理を二重に行わない
	if (m_isDying) return;

	//体力を減らす
	m_health -= damage;
	//体力が0以下になったら死亡処理
	if (m_health <= 0)
	{
		//死亡待機状態をtrueにする
		m_isDying = true;

		//死亡音を鳴らす
		m_pSoundManager.lock()->Play(SoundManager::SoundType::EnemyDeath);

		//死亡エフェクトの再生を依頼する
		m_pEffectManager.lock()->PlayOneShot(
			ResourceLoader::EffectID::FloatingDeath, m_pos);
	}
	//まだ倒れていなければ、当たったことが分かる音を鳴らす
	else
	{
		m_pSoundManager.lock()->Play(SoundManager::SoundType::EnemyHit);
	}
}

void EnemyBase::OnEnemyDead()
{
	//プレイヤーが倒していないが死んだ場合は、撃破数に数えずに消える
	if (m_isCrashed)
	{
		OnDead();
		return;
	}

	//プレイヤーに敵が死んだことを伝える
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();
	if (pPlayer != nullptr)
	{
		pPlayer->AddDefeatedEnemyCount();

		//何で倒されたかも伝える(チュートリアルの判定用)
		switch (m_lastDamageSource)
		{
		case DamageSource::NormalShot:
			pPlayer->AddNormalShotDefeatedCount();
			break;
		case DamageSource::ChargeShot:
			pPlayer->AddChargeShotDefeatedCount();
			break;
		default:
			break;
		}
	}

	OnDead();
}

void EnemyBase::Crash()
{
	//既にプレイヤーに倒されて死亡待機中なら、撃破数に数えるためそのままにする
	if (m_isDying) return;

	//プレイヤーが倒したのではないことを覚えておく
	m_isCrashed = true;
	//爆発して死ぬ
	TakeDamage(m_health);
}

void EnemyBase::LookAtDir(const Vector3& dir)
{
	//Dirの方を向く
	//上下の回転
	float pitchAngle = atan2(dir.y, sqrt(dir.x * dir.x + dir.z * dir.z));
	Quaternion pitch = Quaternion(Vector3(1.0f, 0.0f, 0.0f), pitchAngle);
	//左右の回転
	float yawAngle = atan2(-dir.x, -dir.z);
	Quaternion yaw = Quaternion(Vector3(0.0f, 1.0f, 0.0f), yawAngle);
	m_rotation = yaw * pitch;
}
