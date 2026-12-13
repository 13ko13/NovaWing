#include <algorithm>

#include "Character/Player/Player.h"
#include "ChargeReadyState.h"
#include "ChargeShootState.h"
#include "Manager/BulletManager.h"
#include "Manager/InputManager.h"
#include "Manager/SoundManager.h"
#include "Manager/EffectManager.h"
#include "NormalShootState.h"
#include "Manager/TargetManager.h"
#include "Manager/SettingManager.h"

namespace
{
	// チャージ完了と判定する秒数
	constexpr int charge_comp_frame = 20;
	// 溜めきる前に離した時の通常弾の速度
	constexpr float normal_bullet_speed = 60.0f;
	// 溜めきる前に離した時の通常弾の攻撃力
	constexpr int normal_bullet_attack_power = 10;
	// チャージ完了エフェクトを出す前後位置のオフセット
	constexpr float effect_offset_z = 200.0f;

	// エフェクトの大きさを何フレームかけて小さくするか
	constexpr int change_eff_size_frame = 30;

	// エフェクトの最初の大きさ
	const Vector3 first_effect_scale = Vector3(1.0f, 1.0f, 1.0f);
} // namespace

ChargeShootState::ChargeShootState(
	const std::weak_ptr<Player> pPlayer,
	std::weak_ptr<BulletManager> pBulletManager,
	std::weak_ptr<SoundManager> pSoundManager,
	std::weak_ptr<TargetManager> pTargetManager) :
	IShootState(pPlayer, pBulletManager, pSoundManager, pTargetManager),
	m_effectScale(first_effect_scale)
{
}

ChargeShootState::~ChargeShootState()
{
}

void ChargeShootState::Exit()
{
	// ChargeReadyStateに引き継いでいなければエフェクトを停止する
	// (強制的にステートが変わった場合もここで消える)
	if (!m_isEffectHandedOver)
	{
		m_pPlayer.lock()->GetEffectManager().lock()->Stop(m_chargingPlayEffectH);
	}

	// チャージ中の音を止める
	m_pSoundManager.lock()->Stop(SoundManager::SoundType::Charging);
	// チャージ完了音も止める
	m_pSoundManager.lock()->Stop(SoundManager::SoundType::ChargeComplete);
}

void ChargeShootState::Update()
{
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();

	// 位置を設定(プレイヤーの位置)
	Vector3 playerPos = pPlayer->GetPos();
	// プレイヤーの前方向
	Vector3 playerForward = -pPlayer->GetForward();

	// エフェクトを出す位置
	Vector3 effectPos = playerPos + playerForward * effect_offset_z;

	// エフェクトの位置をプレイヤーの位置に設定する
	pPlayer->GetEffectManager().lock()->SetPos(m_chargingPlayEffectH, effectPos);

	InputManager& input = InputManager::GetInstance();

	// ボタンを押している間時間を計測
	if (input.IsPressed(InputEvent::shoot))
	{
		m_chargeFrame++;

		// ちょうどチャージ完了フレームに到達した瞬間だけ完了音を鳴らす
		if (m_chargeFrame == charge_comp_frame)
		{
			m_pSoundManager.lock()->Play(SoundManager::SoundType::ChargeComplete);
		}
	}
	else
	{
		// 全方向の大きさを下げる
		m_effectScale.x--;
		m_effectScale.y--;
		m_effectScale.z--;
		// 0未満にならないようにクランプする
		m_effectScale.x = std::clamp(m_effectScale.x, 0.0f, m_effectScale.x);
		m_effectScale.y = std::clamp(m_effectScale.y, 0.0f, m_effectScale.y);
		m_effectScale.z = std::clamp(m_effectScale.z, 0.0f, m_effectScale.z);

		// 大きさをセットする
		pPlayer->GetEffectManager().lock()->SetScale(m_chargingPlayEffectH, m_effectScale);

		// もし大きさが0になったらノーマルステートに戻す
		if (m_effectScale.x == 0.0f)
		{
			// ノーマルステートに戻す
			ChangeNormalState();
		}
	}

	if (input.IsReleased(InputEvent::shoot))
	{
		//撃つボタンを離したとき
		OnReleaseShootButton();
	}
}

void ChargeShootState::OnReleaseShootButton()
{
	// もしボタンを離したときにチャージ未完了フレームだったら
	if (m_chargeFrame < charge_comp_frame)
	{
		// 通常弾を発射する
		FireNormalBullet();

		// ノーマルステートに戻す
		ChangeNormalState();

		return;
	}

	// 完了していたら
	SettingManager::ChargeShootType type = SettingManager::GetInstance().GetChargeShootType();
	//現在のチャージショットの撃ち方によって処理を分ける
	if (type == SettingManager::ChargeShootType::Release)
	{
		//離して撃つ設定の場合はすぐに弾を出す
		FireChargeBullet();

		// ノーマルステートに戻す
		ChangeNormalState();

		return;
	}

	//この処理まで到達する場合は撃つボタンをもう一度押す設定の場合
	// エフェクトは待機ステートが引き続き使う
	m_isEffectHandedOver = true;
	// チャージショット待機ステートに遷移する
	ChangeState(
		std::make_shared<ChargeReadyState>(
			m_pPlayer, m_pBulletManager,
			m_pSoundManager, m_pTargetManager
		)
	);
}

void ChargeShootState::ChangeNormalState()
{
	ChangeState(
		std::make_shared<NormalShootState>(
			m_pPlayer,
			m_pBulletManager,
			m_pSoundManager,
			m_pTargetManager
		)
	);
}

void ChargeShootState::FireNormalBullet()
{
	// BulletManagerに通常弾の発射を依頼する
	std::shared_ptr<BulletManager> pBulletManager = m_pBulletManager.lock(); // 一時的にshared_ptrに変換
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();						 // 一時的にshared_ptrに変換
	const Vector3 pos = pPlayer->GetPos();									 // プレイヤーの位置
	const Vector3 vel = -pPlayer->GetForward() * normal_bullet_speed;		 // 速度

	pBulletManager->CreateBullet(
		BulletManager::BulletType::PlayerBullet,
		pos, vel, normal_bullet_attack_power, pPlayer->GetCamera());

	// 発射音を鳴らす
	m_pSoundManager.lock()->Play(SoundManager::SoundType::NormalShoot);
}

void ChargeShootState::Enter()
{
	// チャージフレームをリセットする
	m_chargeFrame = 0;

	//ロック機能を開始
	if (m_pTargetManager.lock() != nullptr)
	{
		m_pTargetManager.lock()->BeginLock();
	}

	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();

	// 位置を設定(プレイヤーの位置)
	Vector3 playerPos = pPlayer->GetPos();
	// プレイヤーの前方向
	Vector3 playerForward = -pPlayer->GetForward();

	// エフェクトを出す位置
	Vector3 effectPos = playerPos + playerForward * effect_offset_z;

	// チャージ中のエフェクトを再生し、そのハンドルをプレイヤーに渡す
	m_chargingPlayEffectH = pPlayer->GetEffectManager().lock()->Play(
		ResourceLoader::EffectID::Charging, effectPos);

	pPlayer->SetChargingEffectHandle(m_chargingPlayEffectH);

	// チャージ中の音を鳴らす
	m_pSoundManager.lock()->Play(SoundManager::SoundType::Charging, false);
}
