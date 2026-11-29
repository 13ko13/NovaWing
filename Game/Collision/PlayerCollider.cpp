#include "PlayerCollider.h"
#include "BulletCollider.h"
#include "SpiderBossBeamCollider.h"
#include "Game/GameObjects/Actors/Character/Player/Player.h"

namespace
{
	//ワームエネミー(頭・胴体共通)に接触した際のプレイヤーへのダメージ
	constexpr int worm_contact_damage = 10;
	//プレイヤーが岩に当たった時のダメージ
	constexpr int hit_rock_damage = 10;
	//プレイヤーがビルに当たった時のダメージ
	constexpr int hit_building_damage = 10;
	//突進する敵に当たった時のダメージ
	constexpr int hit_rush_enemy_damage = 10;
	//2ステージ目のボスの網攻撃で食らうダメージ数
	constexpr int hit_net_damage = 30;
	//2ステージ目のボスの扉攻撃で食らうダメージ数
	constexpr int hit_shutter_damage = 40;
}

PlayerCollider::PlayerCollider(Player& owner) :
	m_owner(owner),
	m_sphere(std::make_shared<SphereShape>())
{
}

std::vector<std::shared_ptr<ColliderShape>> PlayerCollider::GetCollision() const
{
	return { m_sphere };
}

void PlayerCollider::OnCollision(const ICollider& other)
{
	//タグで相手の具体的な型が決まるのでstatic_castしてよい
	switch (other.GetTag())
	{
	case ColliderTag::EnemyBullet:
		m_owner.TakeDamage(static_cast<const BulletCollider&>(other).GetAttackPower());
		break;
	case ColliderTag::BossBeam:
		m_owner.TakeDamage(static_cast<const SpiderBossBeamCollider&>(other).GetDamage());
		break;
	case ColliderTag::RushEnemy:
		m_owner.TakeDamage(hit_rush_enemy_damage);
		break;
	case ColliderTag::Worm:
		m_owner.TakeDamage(worm_contact_damage);
		break;
	case ColliderTag::Rock:
		m_owner.TakeDamage(hit_rock_damage);
		break;
	case ColliderTag::Building:
		m_owner.TakeDamage(hit_building_damage);
		break;
	case ColliderTag::BossNet:
		m_owner.TakeDamage(hit_net_damage);
		break;
	case ColliderTag::BossShutter:
		m_owner.TakeDamage(hit_shutter_damage);
		break;
	default:
		break;
	}
}

bool PlayerCollider::IsCollisionActive() const
{
	//演出などで操作できない間も当たり判定を切る
	return !m_owner.IsDead() && !m_owner.IsInvincible() && !m_owner.IsDisabled();
}

void PlayerCollider::UpdateShape(const Vector3& pos, float radius)
{
	m_sphere->Update(pos, radius);
}
