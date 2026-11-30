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

	//扉攻撃中でなければ判定はない
	if (shutterState == nullptr) return {};

	//左右の板の箱を返す
	return { shutterState->GetLeftPlateBox(), shutterState->GetRightPlateBox() };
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
