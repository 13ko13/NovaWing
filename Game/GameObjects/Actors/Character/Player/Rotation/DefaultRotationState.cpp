#include <cmath>
#include <algorithm>

#include "DefaultRotationState.h"
#include "Manager/EffectManager.h"
#include "Manager/InputManager.h"
#include "Character/Player/Player.h"
#include "Constants/Game.h"

namespace
{
	constexpr float rot_lerp_t = 0.03f;//Lerpに使うtの値
	constexpr float stick_dead_zone = 0.1f;//スティックのデッドゾーン

	//アナログスティックの入力値を-1～1に正規化するための割る数
	constexpr float stick_input_max = 1000.0f;
	//スティック入力から求める機体の最大傾き角度
	constexpr float max_normal_tilt_angle = 45.0f * DX_PI_F / 180.0f;
	//傾けボタンを押している間の機体の最大傾き角度
	constexpr float max_roll_tilt_angle = 90.0f * DX_PI_F / 180.0f;

	//ローリングボタン連続入力を二回押しと判定するまでの許容フレーム
	constexpr int double_press_frame = 30;

	//ローリング1回転(360)にかけるフレーム数
	constexpr float roll_frame = 20;

	//プレイヤーが下にいるときは少し上を向くように補正する
	//プレイヤーがどのくらいの高さにいたら上に向かせるか
	constexpr float low_tilt_start_y = 500.0f;
	//どのぐらい上に傾けるか
	constexpr float low_tilt_max_angle = 17.0f * DX_PI_F / 180.0f;
}

DefaultRotationState::DefaultRotationState(const std::weak_ptr<Player> pPlayer) :
	IRotationState(pPlayer)
{
}

DefaultRotationState::~DefaultRotationState()
{
	//再生中のバレルロールエフェクトが残っていたら止める
	if (m_rollEffectPlayH == -1) return;

	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();
	if (!pPlayer) return;

	std::shared_ptr<EffectManager> pEffectManager = pPlayer->GetEffectManager().lock();
	if (pEffectManager)
	{
		pEffectManager->Stop(m_rollEffectPlayH);
	}
}

void DefaultRotationState::Enter()
{
}

void DefaultRotationState::Update()
{
	InputManager& input = InputManager::GetInstance();

	//左スティックの値を取得して-1～1にする
	Vector2 stick = {
		static_cast<float>(input.GetBufX()) / stick_input_max,
		static_cast<float>(input.GetBufY()) / stick_input_max
	};

	//先に正規化しておく
	float length = std::sqrtf(
		stick.x * stick.x + stick.y * stick.y
	);
	if (length > 1.0f)
	{
		stick.x /= length;
		stick.y /= length;
	}

	if (std::abs(stick.x) < stick_dead_zone)
	{
		stick.x = 0.0f;
	}
	if (std::abs(stick.y) < stick_dead_zone)
	{
		stick.y = 0.0f;
	}

	//weak_ptrからshared_ptrに変換
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();

	float targetAngle;

	//上下入力
	//X軸回転
	//スティックの上下の傾きに合わせて回転する値を決める
	targetAngle = stick.y * max_normal_tilt_angle;
	//下に行くほど回転を上に補正する
	AddLowTilt(pPlayer, targetAngle);
	
	pPlayer->LerpToAngleX(targetAngle, rot_lerp_t);

	//傾けボタンが押されているときだけ最大回転角を大きくする
	if (input.IsPressed(InputEvent::right_rolling) ||
		input.IsPressed(InputEvent::left_rolling))
	{
		//左右入力
		//Y軸回転
		//モデルの前後が逆なので180度回した状態を基準として回転を行う
		targetAngle = DX_PI_F + (stick.x * max_roll_tilt_angle);
		pPlayer->LerpToAngleY(targetAngle, rot_lerp_t);
	}
	//押していない間は大きく回転はしない
	else
	{
		//左右入力
		//Y軸回転
		//モデルの前後が逆なので180度回した状態を基準として回転を行う
		targetAngle = DX_PI_F + (stick.x * max_normal_tilt_angle);
		pPlayer->LerpToAngleY(targetAngle, rot_lerp_t);
	}


	//ローリングボタンが一回押されていたらフレーム更新
	if (m_pushRightRollFrame > 0)
	{
		//更新
		m_pushRightRollFrame++;
		if (m_pushRightRollFrame < double_press_frame)
		{
			//連続で二回入力されたら横に回転する
			if (input.IsTriggered(InputEvent::right_rolling))
			{
				//ローリング開始
				m_pushRightRollFrame = 0;
				m_isStartRolling = true;
				//累計回転量をリセットする
				m_rollSumAngle = 0.0f;
				//回転方向を記録
				m_rollDir = 1;
				PlayRollEffectAndSound();
			}
		}
		else m_pushRightRollFrame = 0;
	}
	//ローリングボタンが一回押されていたらフレーム更新
	if (m_pushLeftRollFrame > 0)
	{
		//更新
		m_pushLeftRollFrame++;
		if (m_pushLeftRollFrame < double_press_frame)
		{
			//連続で二回入力されたら横に回転する
			if (input.IsTriggered(InputEvent::left_rolling))
			{
				//ローリング開始
				m_pushLeftRollFrame = 0;
				m_isStartRolling = true;
				//累計回転量をリセットする
				m_rollSumAngle = 0.0f;
				//回転方向を記録
				m_rollDir = -1;
				PlayRollEffectAndSound();
			}
		}
		else m_pushLeftRollFrame = 0;
	}
	if (input.IsTriggered(InputEvent::right_rolling) &&
		m_pushRightRollFrame < 1 &&
		!m_isStartRolling)
	{
		m_pushRightRollFrame = 1;
	}
	if (input.IsTriggered(InputEvent::left_rolling) &&
		m_pushLeftRollFrame < 1 &&
		!m_isStartRolling)
	{
		m_pushLeftRollFrame = 1;
	}

	if (m_isStartRolling)
	{
		float rotSpeed = 0.0f;
		//1フレーム当たりの回転量
		if (m_rollDir > 0) rotSpeed = (DX_TWO_PI_F) / roll_frame;
		if (m_rollDir < 0) rotSpeed = (-DX_TWO_PI_F) / roll_frame;

		//一定角速度で回転させ続ける
		pPlayer->AddRotationZ(rotSpeed);
		//累計回転量を計算
		m_rollSumAngle += rotSpeed;

		//1周し終わったら終了
		if (m_rollSumAngle >= DX_TWO_PI_F)
		{
			m_isStartRolling = false;
			m_rollSumAngle = 0.0f;
			m_rollDir = 0;
		}
		if (m_rollSumAngle <= -DX_TWO_PI_F)
		{
			m_isStartRolling = false;
			m_rollSumAngle = 0.0f;
			m_rollDir = 0;
		}
	}
	//ローリングが1回入力されたら機体を傾ける
	//連続で二回入力されたら横に回転する
	else if (input.IsPressed(InputEvent::right_rolling))
	{
		//Z軸回転
		//回転を行う
		targetAngle = max_roll_tilt_angle;
		if (pPlayer->IsNearSea()) targetAngle = 0.0f;
		pPlayer->LerpToAngleZ(targetAngle, rot_lerp_t);
	}
	else if (input.IsPressed(InputEvent::left_rolling))
	{
		//Z軸回転
		//回転を行う
		targetAngle = -max_roll_tilt_angle;
		if (pPlayer->IsNearSea()) targetAngle = 0.0f;
		pPlayer->LerpToAngleZ(targetAngle, rot_lerp_t);
	}
	else
	{
		targetAngle = stick.x * max_normal_tilt_angle;
		pPlayer->LerpToAngleZ(targetAngle, rot_lerp_t);
	}

	//バレルロールのエフェクトを機体に追従させる
	if (m_rollEffectPlayH != -1)
	{
		std::shared_ptr<EffectManager> pEffectManager = pPlayer->GetEffectManager().lock();
		if (!pEffectManager->IsPlaying(m_rollEffectPlayH))
		{
			//再生が終わった
			m_rollEffectPlayH = -1;
		}
		else
		{
			pEffectManager->SetPos(m_rollEffectPlayH, pPlayer->GetPos());
			//Z回転はエフェクト内で回しているので渡さない
			//プレイヤーモデルは逆向きに作られているので+DX_PI_Fで補正
			pEffectManager->SetRotation(
				m_rollEffectPlayH,
				Vector3(0.0f, pPlayer->GetRotationY() + DX_PI_F, 0.0f));
		}
	}
}

void DefaultRotationState::AddLowTilt(std::shared_ptr<Player>& pPlayer, float& targetAngle)
{
	//今のプレイヤーの高さをとって、画面下方にいたら
		//レティクルの位置を少し補正してあげるために上を向かせる
	Vector3 playerPos = pPlayer->GetPos();
	//傾け始める高さから画面の下限までを割合として計算
	float lowRatio = (low_tilt_start_y - playerPos.y) /
		(low_tilt_start_y - Game::sea_player_margin);
	//0~1に制限する
	lowRatio = std::clamp(lowRatio, 0.0f, 1.0f);
	//下にいればいるほど上に向きを補正させる
	targetAngle -= lowRatio * low_tilt_max_angle;
}

void DefaultRotationState::PlayRollEffectAndSound()
{
	//ロール方向に合わせて左右どちらのエフェクトを出すか決める
	ResourceLoader::EffectID effectID = (m_rollDir > 0) ?
		ResourceLoader::EffectID::RightBarrelRoll :
		ResourceLoader::EffectID::LeftBarrelRoll;
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();
	m_rollEffectPlayH = pPlayer->GetEffectManager().lock()->Play(effectID, pPlayer->GetPos());

	//横回転の音を鳴らす
	pPlayer->GetSoundManager().lock()->Play(SoundManager::SoundType::BarrelRoll);
}

void DefaultRotationState::Exit()
{
}
