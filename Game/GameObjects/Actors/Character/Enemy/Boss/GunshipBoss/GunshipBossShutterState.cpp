#include "GunshipBossShutterState.h"
#include "Game/Collision/BoxShape.h"
#include "GunshipBoss.h"
#include "Game/GameObjects/Actors/Character/Player/Player.h"
#include "Manager/EffectManager.h"
#include "Manager/DebugManager.h"
#include "GunshipBossMoveState.h"
#include "Manager/SoundManager.h"

namespace
{
	//扉の中心Y座標
	constexpr float shutter_center_y = 800.0f;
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

	//扉が閉まる音を、閉まりきる何フレーム前に鳴らすか
	//(閉まる音は大きい部分が0.3～1.0秒にあるので、それが終わるころに閉まりきって衝撃音が鳴るようにする)
	constexpr int close_se_lead_frame = 60;

	//エフェクトに扉の幅を渡すときの番号
	constexpr int shutter_width_effect_idx = 0;
	//エフェクトに扉の高さを渡すときの番号
	constexpr int shutter_height_effect_idx = 1;
	//エフェクトに扉の閉じるときの進捗を渡すときの番号
	constexpr int shutter_close_progress_eff_idx = 2;
	//エフェクトに震える強さを渡すときの番号
	constexpr int shutter_shake_strength_eff_idx = 3;
}

GunshipBossShutterState::GunshipBossShutterState(std::weak_ptr<GunshipBoss> pBoss) :
	IGunshipBossState(pBoss)
{
	//左右の板の判定の箱を作る
	m_leftPlateBox = std::make_shared<BoxShape>();
	m_rightPlateBox = std::make_shared<BoxShape>();
}

GunshipBossShutterState::~GunshipBossShutterState()
{
}

void GunshipBossShutterState::Enter()
{
	std::shared_ptr<GunshipBoss> pBoss = m_pBoss.lock();

	//ボスの位置から扉の中心を決める
	Vector3 bossPos = pBoss->GetPos();
	//zのみボスを参照
	m_shutterPos = Vector3(0.0f, shutter_center_y, bossPos.z - shutter_offset_z);
	//開いているので板の判定の箱は幅0にしておく
	UpdatePlateBoxes(0.0f);
	//扉の位置にエフェクトを出す
	std::shared_ptr<EffectManager> pEffectManager =
		pBoss->GetEffectManager().lock();
	m_shutterEffectH = pEffectManager->Play(ResourceLoader::EffectID::BossShutter, m_shutterPos);

	//扉の幅と高さをエフェクトに渡す
	pEffectManager->SetDynamicInput(m_shutterEffectH,
		shutter_width_effect_idx, shutter_half_size.x * 2);
	pEffectManager->SetDynamicInput(m_shutterEffectH,
		shutter_height_effect_idx, shutter_half_size.y * 2);
}

void GunshipBossShutterState::Update()
{
	//時間を計測
	m_frame++;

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
	std::shared_ptr<EffectManager> pEffectManager =
		m_pBoss.lock()->GetEffectManager().lock();
	//扉のエフェクトを消す
	pEffectManager->Stop(m_shutterEffectH);
}

void GunshipBossShutterState::Draw()
{
#ifdef _DEBUG
	if (DebugManager::GetInstance().IsDebugDrawEnabled() && IsShutterHitActive())
	{
		//板の判定の箱を描画
		m_leftPlateBox->Draw(0xff0000);
		m_rightPlateBox->Draw(0xff0000);
	}
#endif
}

bool GunshipBossShutterState::IsShutterHitActive() const
{
	//閉まり始めてから閉まっている間だけ当たる
	return m_phase == ShutterPhase::Close || m_phase == ShutterPhase::Closed;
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
	//予備動作中に震える強さを0から1へだんだん上げる
	//震える強さの割合を計算
	float shakePower = static_cast<float>(m_frame) / shake_frame;

	//エフェクトマネージャー
	std::shared_ptr<EffectManager> pEffectManager =
		m_pBoss.lock()->GetEffectManager().lock();

	//エフェクトに扉の震える強さを渡す
	pEffectManager->SetDynamicInput(m_shutterEffectH,
		shutter_shake_strength_eff_idx, shakePower);

	//閉まりきるclose_se_lead_frame前になったら、扉が閉まる音を鳴らす
	//(閉まりきるのは、予備動作が始まってからshake_frame + close_frame後)
	if (m_frame == shake_frame + close_frame - close_se_lead_frame)
	{
		m_pBoss.lock()->GetSoundManager().lock()->Play(SoundManager::SoundType::GunshipShutter);
	}

	//震える時間が終了したら閉じる段階に移行
	if (m_frame >= shake_frame)
	{
		ChangePhase(ShutterPhase::Close);
	}
}

void GunshipBossShutterState::UpdateClose()
{
	//エフェクトマネージャー
	std::shared_ptr<EffectManager> pEffectManager =
		m_pBoss.lock()->GetEffectManager().lock();

	//扉が閉じる進捗を計算
	float closeProgress = static_cast<float>(m_frame) / close_frame;

	//閉じ具合をエフェクトに渡す
	pEffectManager->SetDynamicInput(m_shutterEffectH,
		shutter_close_progress_eff_idx, closeProgress);
	//閉じ具合に合わせて板の判定の箱を伸ばす
	UpdatePlateBoxes(closeProgress);

	//閉じる時間が終わったらClosedへ移る
	if (m_frame >= close_frame)
	{
		ChangePhase(ShutterPhase::Closed);
		//扉の位置に勢いを感じるための叩きつけのエフェクトを出す
		pEffectManager->PlayOneShot(ResourceLoader::EffectID::BossShutterSlam, m_shutterPos);
		//扉が閉まりきった衝撃音を鳴らす
		m_pBoss.lock()->GetSoundManager().lock()->Play(SoundManager::SoundType::GunshipShutterSlam);
	}
}

void GunshipBossShutterState::UpdateClosed()
{
	//closed_frame経ったらFadeOutへ移る
	if(m_frame > closed_frame)
	{
		ChangePhase(ShutterPhase::FadeOut);
	}
}

void GunshipBossShutterState::UpdateFadeOut()
{
	//エフェクトマネージャー
	std::shared_ptr<EffectManager> pEffectManager =
		m_pBoss.lock()->GetEffectManager().lock();

	//フレームからアルファを計算
	//255→0にしたい
	//先に0~1を作って255をかける
	//(1.0 - 割合) * 255
	int alpha = static_cast<int>((1.0f - static_cast<float>(m_frame) / fade_frame) * 255);

	//エフェクト全体のアルファをfade_frameかけて255から0へ下げる
	pEffectManager->SetColor(m_shutterEffectH, 255, 255, 255, alpha);

	//フェードのフレームが終了したらステートを移動に戻す
	if(m_frame >= fade_frame)
	{
		ChangeState(std::make_shared<GunshipBossMoveState>(m_pBoss));
	}
}

void GunshipBossShutterState::UpdatePlateBoxes(float closeProgress)
{
	//板は左右の縁から真ん中へ伸びる(エフェクトと同じ)
	//板1枚の幅
	float plateWidth = shutter_half_size.x * closeProgress;
	//板1枚の箱の半分の大きさ
	Vector3 plateHalfSize = Vector3(plateWidth * 0.5f, shutter_half_size.y, shutter_half_size.z);
	//扉の中心から板の中心までの横の長さ
	float plateOffsetX = shutter_half_size.x - plateWidth * 0.5f;

	//左の板
	m_leftPlateBox->Update(m_shutterPos - Vector3(plateOffsetX, 0.0f, 0.0f), plateHalfSize);
	//右の板
	m_rightPlateBox->Update(m_shutterPos + Vector3(plateOffsetX, 0.0f, 0.0f), plateHalfSize);
}
