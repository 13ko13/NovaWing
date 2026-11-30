#include "GunshipBossFormChangeState.h"
#include "GunshipBoss.h"
#include "Utility/ModelAnimator.h"
#include "GunshipBossMoveState.h"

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
