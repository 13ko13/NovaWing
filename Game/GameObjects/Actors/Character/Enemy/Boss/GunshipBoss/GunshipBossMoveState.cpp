#include <iterator>

#define NOMINMAX
#include "GunshipBossMoveState.h"
#include "GunshipBoss.h"
#include "Utility/Easing.h"
#include "GunshipBossNetState.h"
#include "Utility/ModelAnimator.h"
#include "GunshipBossRocketState.h"
#include "GunshipBossShutterState.h"
#include "Manager/SoundManager.h"

namespace
{
	//移動にかける時間
	constexpr int move_frame = 60;
	//何回移動するか
	constexpr int max_move_count = 3;
	//止まっている間の時間
	constexpr int stop_frame = 120;

	//ボスが動く地点
	//時計回りに順番に回る
	const Vector3 move_point[] =
	{
		Vector3(-1400.0f,1800.0f,0.0f),//左上
		Vector3(0.0f,1900.0f,0.0f),//中央の上
		Vector3(1400.0f,1800.0f,0.0f),//右上
		Vector3(1400.0f,650.0f,0.0f),//右下
		Vector3(0.0f,600.0f,0.0f)//中央の下
	};

	//待機アニメーション名
	constexpr const wchar_t* idle_anim_name = L"Boss2_Armature|Idle";

	//同じ攻撃を最大何回できるか
	constexpr int max_same_attack_count = 2;

	//扉の攻撃を使い始めるHPの割合(最大HPに対して、この割合以下になったら使う)
	constexpr float shutter_start_health_rate = 0.5f;
}

GunshipBossMoveState::GunshipBossMoveState(std::weak_ptr<GunshipBoss> pBoss) :
	IGunshipBossState(pBoss),
	m_animator(pBoss.lock()->GetAnimator())
{
}

GunshipBossMoveState::~GunshipBossMoveState()
{
}

void GunshipBossMoveState::Enter()
{
	//移動する準備を行う
	StartMove();
	//待機アニメーションを再生
	m_animator.Play(idle_anim_name, true);
}

void GunshipBossMoveState::Update()
{
	//フレームの更新
	m_frame++;

	//移動している間
	if (m_isMoving)
	{
		//移動を行う
		UpdateMoving();
	}
	//止まっている間
	else
	{
		UpdateStopping();
	}
}

void GunshipBossMoveState::UpdateStopping()
{
	//止まっている時間が終了したら次の行動を決める
	if (m_frame >= stop_frame)
	{
		//次の行動を決める
		DecideNextAction();
	}
}

void GunshipBossMoveState::DecideNextAction()
{
	//移動した回数が一定回数に到達したら攻撃を行う
	if (m_moveCount >= max_move_count)
	{
		DecideRandomAttack();
	}
	else
	{
		//移動する準備を行う
		StartMove();
	}
}

void GunshipBossMoveState::DecideRandomAttack()
{
	std::shared_ptr<GunshipBoss> pBoss = m_pBoss.lock();
	int randNum = 0;//ランダムな数字

	//選べる攻撃の数
	//扉はAttackTypeの最後なので、HPが減るまでは扉の手前までの数にする
	int selectableAttackNum = static_cast<int>(GunshipBoss::AttackType::Shutter);
	if (pBoss->GetHealth() <= pBoss->GetMaxHealth() * shutter_start_health_rate)
	{
		selectableAttackNum = static_cast<int>(GunshipBoss::AttackType::Max);
	}

	//ボスの同じ攻撃をした回数が定数以上であれば
	//その攻撃を外したランダムな攻撃を行う
	//同じ攻撃をした回数を取得
	int sameAttackCount = pBoss->GetSameAttackCount();
	if (sameAttackCount >= max_same_attack_count)
	{
		//定数以上だったらその攻撃は行わなくなるので種類が一つ減る
		//GetRandは0~nの値を返す。選べる攻撃の数なので合計で-2する
		randNum = GetRand(selectableAttackNum - 2);

		//出た攻撃が外した番号以上なら出た数字に1を足す
		if (randNum >= static_cast<int>(pBoss->GetPrevAttackType()))
		{
			randNum++;
		}
	}
	else
	{
		//GetRandでランダムな攻撃番号を受け取る
		randNum = GetRand(selectableAttackNum - 1);
	}
	//種類に変換
	GunshipBoss::AttackType randAttackType = static_cast<GunshipBoss::AttackType>(randNum);

	//今回の攻撃をボスに記録させる
	pBoss->RecordAttack(randAttackType);

	//番号によって攻撃を決める
	switch (randAttackType)
	{
	case GunshipBoss::AttackType::Net:
		//網攻撃のステートへ移る
		ChangeState(std::make_shared<GunshipBossNetState>(m_pBoss));
		break;
	case GunshipBoss::AttackType::Rocket:
		//ロケット攻撃のステートへ移る
		ChangeState(std::make_shared<GunshipBossRocketState>(m_pBoss));
		break;
	case GunshipBoss::AttackType::Shutter:
		//扉攻撃のステートへ移る
		ChangeState(std::make_shared<GunshipBossShutterState>(m_pBoss));
		break;
	}
}

void GunshipBossMoveState::UpdateMoving()
{
	std::shared_ptr<GunshipBoss> pSharedBoss = m_pBoss.lock();

	//移動にかける時間から見たframeの割合を出す
	float timeRatio = static_cast<float>(m_frame) / move_frame;
	timeRatio = std::min(timeRatio, 1.0f);//1.0に制限

	//イースインアウトの関数を使って移動の割合を出す
	float moveRatio = Easing::EaseInOutQuad(timeRatio);

	//位置をLerpで移動の割合を使って移動させる
	Vector3 pos = Vector3::Lerp(m_startPos, m_endPos, moveRatio);
	pos.z = pSharedBoss->GetPos().z;//zだけは通常の移動
	pSharedBoss->SetPos(pos);

	//移動にかける時間が過ぎたら動きを止める
	//フレームもリセット
	if (m_frame >= move_frame)
	{
		m_isMoving = false;
		m_frame = 0;
		//移動した回数を増やす
		m_moveCount++;
	}
}

void GunshipBossMoveState::StartMove()
{
	//開始地点を現在の位置とする
	m_startPos = m_pBoss.lock()->GetPos();

	//目標地点を入れる
	m_endPos = move_point[m_pBoss.lock()->GetNextPointIdx() % std::size(move_point)];
	//移動する準備を行う
	m_isMoving = true;
	m_frame = 0;

	//移動の音を鳴らす
	m_pBoss.lock()->GetSoundManager().lock()->Play(SoundManager::SoundType::GunshipMove);

	//移動したことを記録する
	m_pBoss.lock()->NextMovePoint();
}

void GunshipBossMoveState::Draw()
{
}

void GunshipBossMoveState::Exit()
{
}
