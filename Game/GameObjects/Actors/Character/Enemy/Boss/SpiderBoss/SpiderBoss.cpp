#include "SpiderBoss.h"
#include "Constants/ShaderRegister.h"
#include "SpiderBossIdleState.h"
#include "Game/GameObjects/Actors/Character/Player/Player.h"
#include "SpiderBossBeamState.h"
#include "Manager/DebugManager.h"
#include "Manager/SoundManager.h"
#include "Manager/EffectManager.h"
#include "Main/Application.h"
#include "Utility/ModelAnimator.h"

namespace
{
	//モデルのサイズ
	const Vector3 model_scale = { 3.0f,3.0f,3.0f };
	//ボーンの番号がいくつ進むごとに足のボーンがあるか
	constexpr int leg_bone_stride = 6;
	//右脚の最初のボーン番号
	constexpr int first_left_leg_idx = 30;
	//片側の足の本数
	constexpr int one_side_leg_num = 3;
	//海の高さ
	constexpr float water_y = 0.0f;
	//モデルの名前
	const std::wstring model_name = L"DeformationSystem|";
	//後ろ移動アニメーションの名前
	const std::wstring idle_anim_name = model_name + L"A_MechISO_WalkBackward";
	//死亡アニメーションの名前
	const std::wstring death_anim_name = model_name + L"A_MechISO_Death|BaseLayer";

	//アニメーションブレンドにかける時間
	constexpr float anim_blend_time = 20.0f;
	//アイドルアニメーションの再生スピード
	constexpr float idle_anim_speed = 0.3f;

	//無敵判定用球の半径
	constexpr float invincible_col_radius = 1500.0f;
	//無敵判定球のY座標オフセット
	const Vector3 invincible_col_offset = Vector3(0.0f,350.0f,0.0f);

	//ダメージ判定球のオフセット位置
	const Vector3 damage_col_offset = Vector3(0.0f, 950.0f, -1300.0f);
	//ダメージ判定用球の半径
	constexpr float damage_col_radius = 310.0f;

	//死亡待機状態になってから死亡音を鳴らすまでのフレーム
	constexpr int death_sound_delay_frame = 90;

	//死亡エフェクトのオフセット
	const Vector3 death_effect_offset = Vector3(0.0f, 1000.0f, 0.0f);

	//死亡アニメーションの再生速度
	constexpr float death_anim_speed = 0.5f;

	//回復するときに、食らったダメージの何割を回復するか
	constexpr float recovery_rate = 0.4f;

	//足音を鳴らす間隔
	constexpr int footstep_interval = 49;

	//点滅が持続する時間
	constexpr int blinking_frame = 30;

	//点滅させる間隔
	constexpr int blinking_interval = 5;
}

SpiderBoss::SpiderBoss(SpiderBossData& data) :
	BossBase(data),
	m_damageCollider(*this),
	m_shieldCollider(*this),
	m_beamCollider(*this),
	m_beamRightTipCollider(*this, true),
	m_beamLeftTipCollider(*this, false)
{
	//位置を反映
	SetPos(data.pos);
	//アニメーターを作成(モデルのハンドルは基底クラスのコンストラクタで読み込み済み)
	m_pAnimator = std::make_unique<ModelAnimator>(m_modelHandle);
}

SpiderBoss::~SpiderBoss()
{
}

void SpiderBoss::OnInit()
{
	//シェーダーに渡す定数バッファを作成
	CreateShaderBuffers();
	//すべての足の位置を取得
	GetAllLegPos();

	//後ろ移動アニメーションを再生
	m_pAnimator->Play(MV1GetAnimIndex(m_modelHandle, idle_anim_name.c_str()), true, idle_anim_speed);

	//ステートを初期化
	m_pState = std::make_shared<SpiderBossIdleState>(
		std::static_pointer_cast<SpiderBoss>(shared_from_this()),
		m_pPlayer
	);
	m_pState->Enter();

	//無敵判定球初期化
	InitCol(m_invincibleHitCol, m_pos, invincible_col_radius, invincible_col_offset);

	//ダメージ判定球初期化
	InitCol(m_damageCol, m_pos, damage_col_radius, damage_col_offset);
}

void SpiderBoss::GetAllLegPos()
{
	//最初の右足の位置(3本)を取得
	for (int i = 1; i < static_cast<int>(LegIndex::BackLeft); i++)
	{
		//脚の位置を取得
		VECTOR rightLegPos = MV1GetFramePosition(
			m_modelHandle, leg_bone_stride * i
		);
		//配列に格納
		m_prevLegPositions.push_back(rightLegPos);
		// 配列に格納
		m_currentLegPositions.push_back(rightLegPos);
	}
	//最初の左足の位置(3本)を取得
	for (int i = 0; i < static_cast<int>(LegIndex::FrontRight); i++)
	{
		//脚の位置を取得
		VECTOR leftLegPos = MV1GetFramePosition(
			m_modelHandle, first_left_leg_idx + leg_bone_stride * i
		);
		//配列に格納
		m_prevLegPositions.push_back(leftLegPos);
		//配列に格納
		m_currentLegPositions.push_back(leftLegPos);
	}
}

void SpiderBoss::InitCol(
	std::shared_ptr<SphereShape> sphere,
	const Vector3& pos,
	const float radius,
	const Vector3& offset)
{
	Vector3 colPos = m_pos;
	colPos += offset;
	sphere = std::make_shared<SphereShape>(pos, invincible_col_radius);
}

void SpiderBoss::Update()
{
	//着地が終了していない間に着地したら
	if (m_velocity.y < 0.0f)
	{
		if (m_pos.y < water_y)
		{
			//まだ着地していなければ着地音を鳴らす
			if (!m_isFirstLanding)
			{
				m_pSoundManager.lock()->Play(SoundManager::SoundType::BossMove);
			}

			//着地完了とする
			m_isFirstLanding = true;
		}
	}

	//海より下に行かないようにする
	if (m_pos.y < water_y)
	{
		m_pos.y = water_y;
	}

	//死亡待機状態じゃない場合の処理
	if (!m_isDying)
	{
		if (m_isAppear)
		{
			//プレイヤーと同じ速度で移動する
			Vector3 myVel = m_pPlayer.lock()->GetVel();
			//zのみコピー
			myVel.y = 0.0f;
			myVel.x = 0.0f;
			SetVel(myVel);

			//足音のクールタイムを進める
			m_footstepCT++;
			//クールタイムが経過していたら足音を鳴らす
			if (m_footstepCT >= footstep_interval)
			{
				m_pSoundManager.lock()->Play(SoundManager::SoundType::BossMove);
				m_footstepCT = 0;
			}

			//ステートの更新
			m_pState->Update();
			//次のステートを取得
			std::shared_ptr<ISpiderBossState> pState = m_pState->GetNextState();
			//次のステートがあればステートを変更する
			if (pState != nullptr)
			{
				//前ステートの出るときの処理
				m_pState->Exit();
				//ステートを変更
				m_pState = pState;
				//切り替え後の入った時の処理
				m_pState->Enter();
			}

			//ダメージを食らっていたら顔面を点滅させる
			if (m_damageBlinkingFrame > 0)
			{
				m_damageBlinkingFrame++;
				if (m_damageBlinkingFrame > blinking_frame)
				{
					m_damageBlinkingFrame = 0;
				}
			}
		}

		//キャラクタークラス共通の処理
		Character::Update();

		//当たり判定の更新
		Vector3 hitColPos = m_pos;
		hitColPos += invincible_col_offset;
		m_invincibleHitCol->Update(hitColPos, invincible_col_radius);

		//ダメージ判定更新
		Vector3 damageColPos = m_pos + damage_col_offset;
		m_damageCol->Update(damageColPos, damage_col_radius);
	}
	//死亡待機状態になった場合
	else
	{
		m_dyingFrame++;

		//死亡待機状態になってから一定フレーム経ったら死亡音を鳴らす
		if (m_dyingFrame == death_sound_delay_frame)
		{
			m_pSoundManager.lock()->Play(SoundManager::SoundType::BossDeath);
		}

		if (m_dyingFrame > m_trueDeadFrame)
		{
			//完全死亡
			OnEnemyDead();
		}
	}

	//今の足の位置を前の足の位置にコピーする
	m_prevLegPositions = m_currentLegPositions;

	//脚の位置を取得するが、インデックスの途中で不要なものが入っているので
	//二回に分けて取得する
	//アニメーターの更新
	m_pAnimator->Update(anim_blend_time);

	//最初の右足の位置(3本)を取得
	for (int i = 1; i < static_cast<int>(LegIndex::BackLeft); i++)
	{
		//脚の位置を取得
		VECTOR rightLegPos = MV1GetFramePosition(
			m_modelHandle, leg_bone_stride * i
		);
		//配列に格納
		m_currentLegPositions[i - 1] = rightLegPos;
	}
	//最初の左足の位置(3本)を取得
	for (int i = 0; i < static_cast<int>(LegIndex::FrontRight); i++)
	{
		//脚の位置を取得
		VECTOR leftLegPos = MV1GetFramePosition(
			m_modelHandle, first_left_leg_idx + leg_bone_stride * i
		);
		//配列に格納
		m_currentLegPositions[i + one_side_leg_num] = leftLegPos;
	}

	//前フレーム海に浸かっていなくて、今フレーム海に浸かっている場合のみエフェクトを出す
	//判定は同じ添え字のみを行う
	for (size_t i = 0; i < m_prevLegPositions.size(); i++)
	{
		if (m_prevLegPositions[i].y > water_y &&
			m_currentLegPositions[i].y < water_y)
		{
			//水しぶきエフェクトを脚の位置に再生する
			const VECTOR& legPos = m_currentLegPositions[i];
			m_pEffectManager.lock()->PlayOneShot(
				ResourceLoader::EffectID::Splash,
				Vector3(legPos.x, legPos.y, legPos.z));
		}
	}
}

void SpiderBoss::Draw()
{
	//モデルに行列を適用
	ApplyMatrix(model_scale, m_pos, m_rotation, m_modelHandle);

	//シェーダに渡すカメラ情報を更新してから
	UpdateShaderMatrixData();

	//モデル描画
	DrawEnemy();

	//ステートごとの描画
	m_pState->Draw();

#ifdef _DEBUG
	if (DebugManager::GetInstance().IsDebugDrawEnabled())
	{
		//無敵判定球の描画
		m_invincibleHitCol->Draw(0xff0000);
		//ダメージ判定球の描画
		m_damageCol->Draw(0xff00ff);
	}
#endif
}

void SpiderBoss::TakeDamage(int damage)
{
	// HPを減らす
	m_health -= damage;

	//被弾音を鳴らす
	m_pSoundManager.lock()->Play(SoundManager::SoundType::BossDamage);

	//点滅開始
	m_damageBlinkingFrame = 1;

	// HP0以下になったら死亡処理を行う
	if (m_health <= 0 &&
		!m_isDying)
	{
		//死亡待機状態をtrueにする
		m_isDying = true;

		//死亡アニメーション再生
		m_pAnimator->Play(death_anim_name.c_str(), false, death_anim_speed);

		//死亡エフェクトを出現させる
		m_pEffectManager.lock()->PlayOneShot(
			ResourceLoader::EffectID::BossDeath, m_pos + death_effect_offset);
	}
}

std::vector<std::shared_ptr<SphereShape>> SpiderBoss::GetBeamSphereL() const
{
	//左のビームの球を返す
	return std::dynamic_pointer_cast<SpiderBossBeamState>(m_pState)->GetLeftBeamSpheres();
}

std::vector<std::shared_ptr<SphereShape>> SpiderBoss::GetBeamSphereR() const
{
	//右のビームの球を返す
	return std::dynamic_pointer_cast<SpiderBossBeamState>(m_pState)->GetRightBeamSpheres();
}

void SpiderBoss::OnHitInvincibleCol(const Position3& effectPos, const int attackPower)
{
	//シールドのエフェクト生成
	m_pEffectManager.lock()->PlayOneShot(
		ResourceLoader::EffectID::BossShield, effectPos);

	//ボスを回復させる
	//食らったダメージの5分の1回復する
	m_health += static_cast<int>(static_cast<float>(attackPower) * recovery_rate);
	//回復しても最大HPを超えないようにする
	m_health = std::clamp(m_health, 0, GetMaxHealth());

	//回復音を鳴らす
	m_pSoundManager.lock()->Play(SoundManager::SoundType::BossRecovery);
}

void SpiderBoss::DrawEnemy()
{
	//ResourceLoaderからボスの法線マップを取得
	//ResourceLoaderのインスタンスを取得
	const ResourceLoader& resourceLoader = ResourceLoader::GetInstance();
	//法線マップ取得
	const int normGraphH = resourceLoader.GetGraphic(
		ResourceLoader::GraphicID::BossNormal);
	//通常時エミッションマップを取得
	const int normalEmissionGraphH = resourceLoader.GetGraphic(
		ResourceLoader::GraphicID::BossEmission);
	//ダメージ時エミッションマップを取得
	const int damageEmissionGraphH = resourceLoader.GetGraphic(
		ResourceLoader::GraphicID::BossEmissionDamage);

	//ハンドルとレジスタ番号をセットで保持しておく
	std::vector<std::pair<int, int>> textures;
	textures.push_back({ ShaderRegister::tex_normal,normGraphH });//法線マップ
	textures.push_back({ ShaderRegister::tex_metalic,-1 });//メタリックマップはないので-1
	if (m_damageBlinkingFrame % (blinking_interval * 2) < blinking_interval)
	{
		//通常時エミッション画像
		textures.push_back({ ShaderRegister::tex_emission,normalEmissionGraphH });
		
	}
	else
	{
		//ダメージ時エミッション画像
		textures.push_back({ ShaderRegister::tex_emission,damageEmissionGraphH });
	}

	textures.push_back({ ShaderRegister::tex_noise,-1 });//ノイズテクスチャも途切れることがないのでなし

	//アウトラインの描画(スキンメッシュなのでtrue)
	DrawOutline(true);

	//DrawWithLightingにペアの配列を渡してモデルを描画
	DrawWithLighting(textures, true);
}
