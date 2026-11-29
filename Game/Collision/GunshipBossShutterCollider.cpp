#include "GunshipBossShutterCollider.h"
#include "Game/GameObjects/Actors/Character/Enemy/Boss/GunshipBoss/GunshipBoss.h"
#include "Game/GameObjects/Actors/Character/Enemy/Boss/GunshipBoss/GunshipBossShutterState.h"
#include "Game/Collision/BoxShape.h"

GunshipBossShutterCollider::GunshipBossShutterCollider(GunshipBoss& owner) :
	m_owner(owner)
{
}

GunshipBossShutterCollider::~GunshipBossShutterCollider()
{
}

std::vector<std::shared_ptr<ColliderShape>> GunshipBossShutterCollider::GetCollision() const
{
	//現在が扉攻撃の状態かを調べる
	std::shared_ptr<GunshipBossShutterState> shutterState =
		std::dynamic_pointer_cast<GunshipBossShutterState>(m_owner.GetCurrentState());

	//扉攻撃のboxをうけとる　
	std::shared_ptr<BoxShape> box = shutterState->GetShutterBox();
	//ColliderShapeの配列に入れて返す
	std::vector<std::shared_ptr<ColliderShape>> colliders;
	colliders.push_back(box);

	//ColliderShapeとして返す
	return colliders;
}

ColliderTag GunshipBossShutterCollider::GetTag() const
{
	return ColliderTag::BossShutter;
}

void GunshipBossShutterCollider::OnCollision(const ICollider& other)
{
}

bool GunshipBossShutterCollider::IsCollisionActive() const
{
	//ボスが生きていて、今のステートが扉攻撃のステートかつ
	//扉の判定が有効な状態だったらtrueを返す
	std::shared_ptr<GunshipBossShutterState> shutterState =
		std::dynamic_pointer_cast<GunshipBossShutterState>(m_owner.GetCurrentState());

	return !m_owner.IsDead() && shutterState != nullptr && shutterState->IsShutterHitActive();
}

int GunshipBossShutterCollider::GetOwnerID() const
{
	return m_owner.GetID();
}
