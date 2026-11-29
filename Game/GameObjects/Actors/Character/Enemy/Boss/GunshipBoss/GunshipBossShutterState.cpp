#include "GunshipBossShutterState.h"
#include "Game/Collision/BoxShape.h"
#include "GunshipBoss.h"
#include "Game/GameObjects/Actors/Character/Player/Player.h"

namespace
{
	//扉の中心Y座標
	constexpr float shutter_center_y = 500.0f;
	//ボスのどれぐらい前に出すか
	constexpr float shutter_offset_z = 100.0f;
	//扉の判定に使用する箱の半分の大きさ
	const Vector3 shutter_half_size = Vector3(1800.0f, 500.0f, 50.0f);
	//予備動作に移行するときのプレイヤーまでの距離
	constexpr float shake_start_dist = 1800.0f;

	//予備動作を何フレーム行うか
	constexpr int shake_frame = 80;
	//どのぐらいの時間をかけて扉が閉まるか
	constexpr int close_frame = 8;
	//閉まっている間の時間
	constexpr int closed_frame = 60;
	//消えるまでの長さ
	constexpr int fade_frame = 30;
}

GunshipBossShutterState::GunshipBossShutterState(std::weak_ptr<GunshipBoss> pBoss) :
	IGunshipBossState(pBoss)
{
	//箱の判定を作る
	m_shutterBox = std::make_shared<BoxShape>();
}

GunshipBossShutterState::~GunshipBossShutterState()
{
}

void GunshipBossShutterState::Enter()
{
	//ボスの位置から扉の中心を決める
	Vector3 bossPos = m_pBoss.lock()->GetPos();
	//zのみボスを参照
	m_shutterPos = Vector3(0.0f, shutter_center_y, bossPos.z - shutter_offset_z);
	//扉の位置と大きさから当たり判定を作る
	m_shutterBox->Update(m_shutterPos, shutter_half_size);
}

void GunshipBossShutterState::Update()
{
	//段階ごとに処理を分割する
	switch (m_phase)
	{
	case ShutterPhase::Wait://待機
		UpdateWait();
		break;

	case ShutterPhase::Shake://予備動作
		UpdateShake();
		break;

	case ShutterPhase::Close://閉じる
		UpdateClose();
		break;

	case ShutterPhase::Closed://閉じた後
		UpdateClosed();
		break;

	case ShutterPhase::FadeOut://消えるとき
		UpdateFadeOut();
		break;
	}
}

void GunshipBossShutterState::Exit()
{
}

void GunshipBossShutterState::Draw()
{
}

bool GunshipBossShutterState::IsShutterHitActive() const
{
	return false;
}

void GunshipBossShutterState::ChangePhase(ShutterPhase nextPhase)
{
	//次の段階に切り替えて、フレームをリセットする
	m_phase = nextPhase;
	m_frame = 0;
}

void GunshipBossShutterState::UpdateWait()
{
	//扉のzからプレイヤーまでのzが一定以下になったら予備動作へ移る
	float toPlayerZ = 0.0f;
	std::shared_ptr<GunshipBoss> pBoss = m_pBoss.lock();//ボス

	Vector3 playerPos = pBoss->GetPlayer().lock()->GetPos();//プレイヤーの位置
	//Zのみを使用したプレイヤーまでの距離
	toPlayerZ = (Vector3(0.0f, 0.0f, m_shutterPos.z) - Vector3(0.0f, 0.0f, playerPos.z)).Length();

	if (toPlayerZ < shake_start_dist)
	{
		//予備動作に移行
		ChangePhase(ShutterPhase::Shake);
	}
}

void GunshipBossShutterState::UpdateShake()
{
	//予備動作
}

void GunshipBossShutterState::UpdateClose()
{
}

void GunshipBossShutterState::UpdateClosed()
{
}

void GunshipBossShutterState::UpdateFadeOut()
{
}
