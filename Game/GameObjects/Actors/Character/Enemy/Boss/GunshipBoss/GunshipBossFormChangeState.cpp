#include "GunshipBossFormChangeState.h"
#include "GunshipBoss.h"
#include "Utility/ModelAnimator.h"
#include "GunshipBossMoveState.h"
#include "Manager/EffectManager.h"

namespace
{
	//よろめきのアニメーションの名前
	constexpr const wchar_t* stagger_anim_name = L"Boss2_Armature|Stagger";
}

GunshipBossFormChangeState::GunshipBossFormChangeState(const std::weak_ptr<GunshipBoss> pBoss) :
	IGunshipBossState(pBoss)
{
}

GunshipBossFormChangeState::~GunshipBossFormChangeState()
{
}

void GunshipBossFormChangeState::Enter()
{
	//よろめきのアニメーションを再生する
	m_pBoss.lock()->GetAnimator().Play(stagger_anim_name, false);

	//第二形態に切り替える
	m_pBoss.lock()->ChangeToSecondForm();
	//爆発エフェクトを壊れる場所に出す
	m_pBoss.lock()->GetEffectManager().lock()->PlayOneShot(
		ResourceLoader::EffectID::FloatingDeath, m_pBoss.lock()->GetWeakSphereRight()->GetPos());
}

void GunshipBossFormChangeState::Update()
{
	//アニメーションが終わったら移動ステートに戻る
	if (m_pBoss.lock()->GetAnimator().IsEnd())
	{
		ChangeState(std::make_shared<GunshipBossMoveState>(m_pBoss));
	}
}

void GunshipBossFormChangeState::Exit()
{
}

void GunshipBossFormChangeState::Draw()
{
}
