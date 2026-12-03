#define NOMINMAX

#include "GameCamera.h"
#include "Game/GameObjects/Actors/Character/Player/Player.h"
#include "Constants/Game.h"
#include "Manager/LightingManager.h"

namespace
{
	// プレイヤーの移動に対してカメラの移動をどれぐらいにするか
	constexpr float camera_move_strength_y = 0.5f;
	constexpr float camera_move_strength_x = 1.0f;
	constexpr float camera_move_strength = 1.0f;

	// カメラのYオフセット
	constexpr float camera_offset_y = 250.0f;

	// プレイヤーからどれぐらい離したZ位置にカメラを置くか
	constexpr float camera_offset_z = 230.0f;

	//ズーム時の距離判定閾値
	constexpr float zoom_dist_thresould = 100.0f;

	// カメラのLerpに使うtの値
	constexpr float lerp_t = 0.09f;

	// カメラからターゲットまでの距離
	constexpr float camera_to_target = 38000.0f;

	//カメラが左右に動ける上限
	constexpr float camera_move_limit_x = 1000.0f;
	//横の向きに倍率をかけて横を向きすぎないようにする
	constexpr float camera_yaw_rate = 0.4f;

	//ボス登場時
	//動画のカメラ位置に移動するのにかける時間
	constexpr int movie_view_move_frame = 60;
	//動画のカメラ位置
	const Vector3 movie_start_view_pos = Vector3(0.0f, 600.0f, 0.0f);
	//Zだけはプレイヤーより300前に行かせる
	constexpr float movie_start_view_offset_z = 300.0f;
}

GameCamera::GameCamera(const std::shared_ptr<Player> pPlayer)
{
	// 受け取ったshared_ptrプレイヤーをweakプレイヤーに入れる
	m_pPlayer = pPlayer;

	// ターゲットの位置を更新
	UpdateTargetPos();

	// プレイヤーの位置
	Vector3 playerPos = pPlayer->GetPos();

	// 初期位置を設定
	// プレイヤーが動くと、カメラもプレイヤーよりも小さい量で移動する
	m_pos.x = playerPos.x * camera_move_strength_x;
	// yはxよりも小さく動いて、海面より下にはならないようにする
	m_pos.y = playerPos.y * camera_move_strength_y * -1.0f + camera_offset_y;
	m_pos.y = std::max(m_pos.y, Game::sea_camera_margin);
	// zはプレイヤーよりも少し手前
	m_pos.z = playerPos.z - camera_offset_z;

	//前フレームの位置に初期位置を保存しておく
	m_prevPos = m_pos;
}

GameCamera::~GameCamera()
{
}

void GameCamera::Draw()
{
}

void GameCamera::UpdatePosition()
{
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();
	// プレイヤーの位置
	Vector3 playerPos = pPlayer->GetPos();
	
	//もしズームスピードに値が入っていればズームを行う
	if (m_zoomSpeed > 0.0f)
	{
		//ターゲットオブジェクト
		//自分の位置からズーム対象の位置まで
		Vector3 zoomTargetPos = m_targetPos -
		Vector3(0.0f, 0.0f, m_zoomLimit);
		
		float cameraToTargetDist = (zoomTargetPos - m_pos).Length();
		
		m_pos = Vector3::Lerp(m_pos, zoomTargetPos, m_zoomSpeed);
		
		if (cameraToTargetDist < zoom_dist_thresould)
		{
			m_zoomSpeed = 0.0f;
		}
	}
	//ズーム中はプレイヤー追従をやめる
	else
	{
		// ターゲットの位置を更新
		UpdateTargetPos();
		
		// ターゲットの位置も補間する
		m_targetPos = Vector3::Lerp(m_prevTargetPos, m_targetPos, lerp_t);
		
		// プレイヤーが動くと、カメラもプレイヤーよりも小さい量で移動する
		m_pos.x = playerPos.x * camera_move_strength_x;
		//移動できる範囲を制限
		m_pos.x = std::clamp(m_pos.x, -camera_move_limit_x, camera_move_limit_x);
		// yはxよりも小さく動いて、海面より下にはならないようにする
		m_pos.y = playerPos.y * camera_move_strength_y + camera_offset_y;
		m_pos.y = std::max(m_pos.y, Game::sea_camera_margin);
		// zはプレイヤーよりも少し手前
		m_pos.z = playerPos.z - camera_offset_z;
		
		//前フレームのカメラの位置から今のフレームの位置まで補間する
		m_pos = Vector3::Lerp(m_prevPos, m_pos, lerp_t);
		
		// カメラの揺れを更新して、カメラの位置に加算する
		m_pos += UpdateShake();
	}

	//ボス登場中で、揺れの残りフレームが60以下ならボスの出現用のカメラまで補間する
	if (m_shakeFrame <= movie_view_move_frame && m_movieViewFrame > 0)
	{
		UpdateBossAppearCamera();
	}

	//プレイヤーとの距離を計算してライティングマネージャーに渡す
	float cameraToPlayerDist = (playerPos - m_pos).Length();
	LightingManager::GetInstance().SetStartDisolveDist(cameraToPlayerDist);
}

void GameCamera::OnShake(float power, int frame)
{
	m_shakePower = power;
	m_shakeFrame = frame;

	//フラグを立てる
	m_isShake = true;
}

void GameCamera::OnZoomUp(
		float zoomSpeed,
		std::weak_ptr<GameObject> pTargetObject,
		float zoomLimit,
		float offsetY
)
{
	//ズームさせる速度を保持
	m_zoomSpeed = zoomSpeed;
	//ズームしたときの最低距離も保持
	m_zoomLimit = zoomLimit;

	//ターゲットオブジェクトの位置も保持
	//オフセット計算
	Vector3 offset = Vector3(0.0f, offsetY, 0.0f);
	m_targetPos = pTargetObject.lock()->GetPos() + offset;

	//ズームが始まったら動画のカメラは終了させる
	m_movieViewFrame = 0;
}

void GameCamera::ChangeBossAppearCamera()
{
	//動画を見始めたことがわかるようにしたいので、経過フレームに1をいれる
	m_movieViewFrame = 1;
	//動画開始前の位置を覚えておく
	m_movieViewStartPos = m_pos;
}

Vector3 GameCamera::UpdateShake()
{
	if (m_shakeFrame < 0)
	{
		//フラグを降ろす
		m_isShake = false;
		return Vector3(0.0f, 0.0f, 0.0f);
	}

	m_shakeFrame--;
	// ランダムな方向のベクトルを作る
	float randX = (static_cast<float>(rand()) / RAND_MAX - 0.5f) * 2.0f; //-1.0f～1.0fの乱数
	float randY = (static_cast<float>(rand()) / RAND_MAX - 0.5f) * 2.0f;
	float randZ = (static_cast<float>(rand()) / RAND_MAX - 0.5f) * 2.0f;

	Vector3 shakeVec = { randX, randY, randZ };
	// ベクトルを正規化して、m_shakePowerをかける
	shakeVec.Normalize();
	shakeVec *= m_shakePower;
	return shakeVec;
}

void GameCamera::UpdateTargetPos()
{
	// プレイヤーの位置を取得して、追従する
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();
	if (pPlayer != nullptr) // Nullチェック
	{
		// 宙返り中ではないときのみ
		// プレイヤーから見たかなり前のほうをターゲットとする
		if (!pPlayer->IsSomersault())
		{
			// Vector3 lookDir = -pPlayer->GetForward();
			// lookDir.x *= camera_yaw_rate;
			// m_targetPos = pPlayer->GetPos() + lookDir * camera_to_target;

			//カメラの回転が気持ち悪いので一旦注視点を見るのではなくずっと前を見るようにする
			m_targetPos = m_pos + Vector3(0.0f, 0.0f, camera_to_target);
		}
	}
}

void GameCamera::UpdateBossAppearCamera()
{
	//動画を見ている間の時間を計測
	m_movieViewFrame++;
	//動画開始前の位置から動画開始時の位置まで移動する時間の進捗を割合で出す
	float progress = static_cast<float>(m_movieViewFrame) / movie_view_move_frame;

	//プレイヤーの位置
	Vector3 playerPos = m_pPlayer.lock()->GetPos();

	//今の位置から動画のカメラの位置を、動画の進み具合で移動するように補間
	Vector3 viewPos = movie_start_view_pos;//カメラの目標地点
	viewPos.z += playerPos.z + movie_start_view_offset_z;//ZだけはプレイヤーZを参照する必要がある
	m_pos = Vector3::Lerp(m_movieViewStartPos, viewPos, progress);
}
