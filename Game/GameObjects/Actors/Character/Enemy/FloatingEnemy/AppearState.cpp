#define NOMINMAX

#include <algorithm>

#include "AppearState.h"
#include "Utility/Vector3.h"
#include "FloatingEnemy.h"
#include "ActiveState.h"
#include "Utility/ModelAnimator.h"
#include "Character/Player/Player.h"
#include "Main/Application.h"

namespace
{
	//出現条件の距離
	constexpr float appear_distance = 5000.0f;
	//画面に映らなくなる距離を探すときに、1回で外側に離す距離
	constexpr float enter_distance_step = 500.0f;
	//画面に映らなくなる距離を探すときの上限
	constexpr float max_enter_distance = 20000.0f;
	//画面に映っているかを調べる箱の大きさの半分(モデルが少しでも映らないように)
	constexpr float view_check_half_size = 300.0f;
	//入ってくるのにかける時間
	constexpr float enter_frame = 80.0f;
	//待機アニメーション名前
	const wchar_t* idle_anim_name = L"01_Idle_Fly";
}

AppearState::AppearState(std::weak_ptr<FloatingEnemy> pEnemy):
	IFloatingEnemyState(pEnemy)
{
}

AppearState::~AppearState()
{

}

void AppearState::Enter()
{
	//アニメータを取得
	std::shared_ptr<FloatingEnemy> pEnemy = m_pEnemy.lock();
	ModelAnimator& animator = pEnemy->GetAnimator();

	//Idleアニメーション再生
	animator.Play(idle_anim_name, true);

	//配置された位置を最後に止まる位置として覚えておく
	m_targetPos = pEnemy->GetPos();

	//入ってくるまでは隠しておく
	pEnemy->SetHidden(true);
}

void AppearState::Update()
{
	std::shared_ptr<FloatingEnemy> pEnemy = m_pEnemy.lock();

	//まだ入ってきていないときは、プレイヤーが近づくのを待つ
	if (!m_isEntering)
	{
		//プレイヤーの位置を取得
		Vector3 playerPos = pEnemy->GetPlayer().lock()->GetPos();
		//距離が一定(出現条件)以下になったら入ってくる
		Vector3 delta = playerPos - m_targetPos;
		float length = delta.Length();
		if (length < appear_distance)
		{
			StartEntering();
		}
		return;
	}

	//フレームを更新(タイムスケール分足す)
	float timeScale = Application::GetInstance().GetTimeScale();
	m_frame += timeScale;

	//進行度
	float progress = m_frame / enter_frame;
	progress = std::min(progress, 1.0f);

	//だんだんゆっくり止まるようにする
	float easeOut = 1.0f - (1.0f - progress) * (1.0f - progress);

	//最初はm_enterDistanceで、進むほど止まる位置に近づく
	float remainingDist = m_enterDistance * (1.0f - easeOut);
	//位置を計算
	pEnemy->SetPos(m_targetPos + m_outwardDir * remainingDist);

	//進行度が1になったらActiveStateに変更する
	if (progress >= 1.0f)
	{
		ChangeState(std::make_shared<ActiveState>(pEnemy));
	}
}

void AppearState::Exit()
{
}

void AppearState::StartEntering()
{
	std::shared_ptr<FloatingEnemy> pEnemy = m_pEnemy.lock();

	//画面外側への方向を計算する
	//前後を使わず画面の上下左右だけとする
	Vector3 playerPos = pEnemy->GetPlayer().lock()->GetPos();
	Vector3 toTarget = m_targetPos - playerPos;
	m_outwardDir = Vector3(toTarget.x, toTarget.y, 0.0f);
	//下には海があるので、下からは入ってこさせない
	//下向きなら上下をなくして横から入ってくるようにする
	if (m_outwardDir.y < 0.0f) m_outwardDir.y = 0.0f;
	//もし長さが0なら上に行かせる
	if (m_outwardDir.Length() == 0.0f) m_outwardDir = Vector3(0.0f, 1.0f, 0.0f);
	//そうでなければ長さを1にする
	else m_outwardDir.Normalize();

	//画面に映らなくなる距離を探す
	//止まる位置から外側に少しずつ離していき、映らなくなったところで止める
	//(遠くにいるほど画面に映る範囲が広いので、決まった距離では画面内に残ってしまう)
	m_enterDistance = 0.0f;
	while (m_enterDistance < max_enter_distance)
	{
		m_enterDistance += enter_distance_step;
		//この距離での位置
		Vector3 startPos = m_targetPos + m_outwardDir * m_enterDistance;
		//モデルが入るぐらいの箱で調べる
		Vector3 boxMin = startPos - Vector3(view_check_half_size, view_check_half_size, view_check_half_size);
		Vector3 boxMax = startPos + Vector3(view_check_half_size, view_check_half_size, view_check_half_size);
		//CheckCameraViewClip_Boxは、視界に入っていないときにTRUEを返す
		if (CheckCameraViewClip_Box(boxMin.ToDxLib(), boxMax.ToDxLib())) break;
	}

	//画面の外に置いてから見えるようにする
	pEnemy->SetPos(m_targetPos + m_outwardDir * m_enterDistance);
	pEnemy->SetHidden(false);

	//入ってきている途中にする
	m_isEntering = true;
}
