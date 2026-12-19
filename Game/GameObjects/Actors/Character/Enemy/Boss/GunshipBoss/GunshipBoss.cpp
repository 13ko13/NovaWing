#include <cassert>
#include <cmath>

#include "GunshipBoss.h"
#include "Manager/ResourceLoader.h"
#include "Constants/ShaderRegister.h"
#include "Utility/ModelAnimator.h"
#include "Game/GameObjects/Actors/Character/Player/Player.h"
#include "IGunshipBossState.h"
#include "GunshipBossMoveState.h"
#include "Manager/DebugManager.h"
#include "Game/Collision/SphereShape.h"
#include "Game/Collision/GunshipBossWeakCollider.h"
#include "GunshipBossNetState.h"
#include "Game/Collision/CapsuleShape.h"
#include "Game/Collision/GunshipBossBodyCollider.h"
#include "Game/GameObjects/Bullet/BulletBase.h"
#include "Manager/EffectManager.h"

namespace
{
	//待機アニメーション名
	constexpr const wchar_t* idle_anim_name = L"Boss2_Armature|Idle";
	//死亡アニメーション名
	constexpr const wchar_t* death_anim_name = L"Boss2_Armature|Death";

	//左右の弱点のボーン名
	//左の弱点
	constexpr const wchar_t* weak_bone_name_left = L"Weak_L";
	//右の弱点
	constexpr const wchar_t* weak_bone_name_right = L"Weak_R";

	//アニメーションのブレンドの速さ
	constexpr float anim_blend_frame = 16.0f;
	//のけぞりに切り替えるときのブレンドの速さ
	constexpr float flinch_blend_frame = 3.0f;

	//ボスの大きさ
	constexpr float boss_scale = 1.5f;

	//弱点の球の半径
	constexpr float weak_sphere_radius = 200.0f * boss_scale;

	//胴体のボーン名(原点は胴体の中心)
	constexpr const wchar_t* body_bone_name = L"Body";
	//胴体のカプセルの、中心から両端までの横の長さ(腕の付け根が±400あたり)
	constexpr float body_capsule_half_length = 250.0f * boss_scale;
	//胴体のカプセルの半径(胴体の高さ約650を覆う)
	constexpr float body_capsule_radius = 330.0f * boss_scale;
	//胴体のカプセルを胴体の中心からどれだけ前(-Z、プレイヤー側)に出すか
	//中心のままだと前の面がz=-330で、顔(前面)より奥で弾が当たって見えるため
	constexpr float body_capsule_front_offset = 250.0f * boss_scale;

	//放熱中のポッドに当たったときのダメージ倍率
	constexpr float weak_open_damage_rate = 2.0f;
	//ダメージが減らされる弾のダメージ倍率
	constexpr float reduced_damage_rate = 1.0f / 5.0f;

	//死亡待機に入ってから死亡音を鳴らすまでのフレーム数
	constexpr int death_sound_delay_frame = 90;
	//死亡待機に入ってから、後ろに開いたジッパーの口へ吸い込まれ始めるまでのフレーム数
	//(死亡アニメーションが終わり、口が開いている途中)
	constexpr int death_shrink_start_frame = 210;
	//吸い込まれて大きさが0になるまでにかけるフレーム数(口が閉じ始める262Fより前に終わる)
	constexpr int death_shrink_frame = 45;
	//死亡エフェクトの口の真ん中の、ボスの位置から見た位置(下に500、奥に2000)
	//(ボスの奥行きは約±1200で、プレイヤーの方へ傾くと奥へ1600くらいまで来るので、口はそれより奥)
	//(手前にある顔ほど画面の下に映るので、口の真ん中を下げてボス全体を口の中に収める)
	const Vector3 death_mouth_offset = Vector3(0.0f, -500.0f, 2000.0f);
}

GunshipBoss::GunshipBoss(GunshipBossData& data) :
	BossBase(data),
	m_netCol(*this),
	m_shutterCol(*this)
{
	//位置を設定
	SetPos(data.pos);
	//大きさを設定
	SetScale(Vector3(boss_scale, boss_scale, boss_scale));
	//アニメーターのポインタを作成
	m_pAnimator = std::make_unique<ModelAnimator>(m_modelHandle);
	//弱点のコライダーを作成
	m_pWeakCol = std::make_unique<GunshipBossWeakCollider>(*this);
	//胴体のコライダーを作成
	m_pBodyCol = std::make_unique<GunshipBossBodyCollider>(*this);
}

GunshipBoss::~GunshipBoss()
{
	//弱点の煙を残さない
	std::shared_ptr<EffectManager> pEffectManager = m_pEffectManager.lock();
	if (pEffectManager != nullptr && m_ventSmokeHandleLeft >= 0)
	{
		pEffectManager->Stop(m_ventSmokeHandleLeft);
		pEffectManager->Stop(m_ventSmokeHandleRight);
	}
}

void GunshipBoss::OnInit()
{
	//シェーダーに渡す定数バッファを作成(これがないと描画時に空のバッファを使ってしまう)
	CreateShaderBuffers();

	//弱点の球の初期化
	InitWeakSphere();
	//胴体のカプセルの初期化
	InitBodyCapsule();

	//待機アニメーションを再生
	m_pAnimator->Play(idle_anim_name, true);

	//移動ステートのポインタを作成
	//コンストラクタ内で作ろうとするとまだGunshipBossのポインタが作られていないのでOnInitで呼ぶ
	m_pState = std::make_shared<GunshipBossMoveState>(
		std::static_pointer_cast<GunshipBoss>(shared_from_this()));
	//ステートの開始処理を呼ぶ
	m_pState->Enter();
}

void GunshipBoss::InitWeakSphere()
{
	//弱点の位置を取得
	m_weakBoneIdxLeft = MV1SearchFrame(m_modelHandle, weak_bone_name_left);
	m_weakBoneIdxRight = MV1SearchFrame(m_modelHandle, weak_bone_name_right);
	assert(m_weakBoneIdxLeft >= 0 && "弱点のボーン名を間違えている");
	assert(m_weakBoneIdxRight >= 0 && "弱点のボーン名を間違えている");

	Vector3 spherePosLeft;
	Vector3 spherePosRight;
	spherePosLeft = MV1GetFramePosition(m_modelHandle, m_weakBoneIdxLeft);
	spherePosRight = MV1GetFramePosition(m_modelHandle, m_weakBoneIdxRight);

	//弱点の位置に球を配置
	m_pWeakSphereLeft = std::make_shared<SphereShape>(
		spherePosLeft, weak_sphere_radius);
	m_pWeakSphereRight = std::make_shared<SphereShape>(
		spherePosRight, weak_sphere_radius);
}

void GunshipBoss::InitBodyCapsule()
{
	//胴体のボーンを探す
	m_bodyBoneIdx = MV1SearchFrame(m_modelHandle, body_bone_name);
	assert(m_bodyBoneIdx >= 0 && "胴体のボーン名を間違えている");

	//位置はUpdateBodyCapsuleで合わせるので、ここでは形だけ作る
	m_pBodyCapsule = std::make_shared<CapsuleShape>(
		Vector3(), Vector3(), body_capsule_radius);
	UpdateBodyCapsule();
}

void GunshipBoss::UpdateBodyCapsule()
{
	//胴体の中心(アニメーションでのけぞると動くのでボーンから取る)
	Vector3 bodyPos;
	bodyPos = MV1GetFramePosition(m_modelHandle, m_bodyBoneIdx);
	//顔(前面)で弾が当たるように、前(-Z)に出す
	bodyPos.z -= body_capsule_front_offset;
	//弱点が出ていない間は、ここを顔としてロックオンで狙う
	m_facePos = bodyPos;

	//胴体は横に長いので、中心から左右に伸ばしたカプセルにする
	Vector3 halfLength = Vector3(body_capsule_half_length, 0.0f, 0.0f);
	m_pBodyCapsule->Update(bodyPos - halfLength, bodyPos + halfLength, body_capsule_radius);
}

void GunshipBoss::Update()
{
	//ボスが生きている間は普通の動きを行う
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

			//ステートの更新
			UpdateState();

			//プレイヤーの方向を向く
			LookAtDir((m_pPlayer.lock()->GetPos() - m_pos).Normalized());
		}
		//BossBase(Character)の更新処理を呼ぶ
		BossBase::Update();
	}
	else
	{
		m_dyingFrame++;
		//少し遅れて死亡音を鳴らす
		//(今は仮で1ステージ目のボスと同じ音)
		if (m_dyingFrame == death_sound_delay_frame)
		{
			m_pSoundManager.lock()->Play(SoundManager::SoundType::BossDeath);
		}
		//後ろのジッパーの口へ吸い込まれる
		UpdateSwallowed();
		//死亡待機の時間が経ったら本当に死ぬ
		if (m_dyingFrame >= m_trueDeadFrame)
		{
			//死亡処理呼ぶ
			OnEnemyDead();
		}
	}

	//ダメージを受けたら赤くするエフェクトを更新
	UpdateDamageEffColor();

	//のけぞり中はすぐ切り替わるように短くブレンドする
	float blendFrame = anim_blend_frame;
	if (!m_isDying && IsFlinching())
	{
		blendFrame = flinch_blend_frame;
	}
	//アニメーターを更新させる
	m_pAnimator->Update(blendFrame);

	Vector3 weakBonePosL;
	Vector3 weakBonePosR;
	weakBonePosL = MV1GetFramePosition(m_modelHandle, m_weakBoneIdxLeft);
	weakBonePosR = MV1GetFramePosition(m_modelHandle, m_weakBoneIdxRight);
	//弱点の球の更新
	m_pWeakSphereLeft->Update(weakBonePosL, weak_sphere_radius);
	m_pWeakSphereRight->Update(weakBonePosR, weak_sphere_radius);
	//胴体のカプセルの更新
	UpdateBodyCapsule();

	//弱点の煙の更新
	UpdateVentSmoke(weakBonePosL, weakBonePosR);

	//ロックオンで狙う場所の更新
	UpdateLockPoint();
}

void GunshipBoss::UpdateSwallowed()
{
	//吸い込まれ始める前は何もしない
	if (m_dyingFrame < death_shrink_start_frame) return;

	//吸い込まれる進み具合(0:始まり、1:大きさが0)
	float progress = static_cast<float>(m_dyingFrame - death_shrink_start_frame) / death_shrink_frame;
	progress = std::fmin(progress, 1.0f);
	//だんだん速く吸い込まれるように2乗する
	float easedProgress = progress * progress;

	//口の真ん中へ近づきながら、大きさを0にしていく
	SetPos(m_deathStartPos + death_mouth_offset * easedProgress);
	float scale = boss_scale * (1.0f - easedProgress);
	SetScale(Vector3(scale, scale, scale));
}

bool GunshipBoss::IsSwallowed() const
{
	//死亡待機中で、吸い込まれ終わっていたらtrue
	return m_isDying && m_dyingFrame >= death_shrink_start_frame + death_shrink_frame;
}

std::vector<ICollider*> GunshipBoss::GetColliders()
{
	//死亡待機中ならコライダーを返さない
	if (m_isDying) return {};

	//ICollider*に変換して返す
	//弱点は胴体より先に並べる(胴体と弱点は離れているが、念のため弱点を優先して判定する)
	return { &m_netCol,&m_shutterCol, m_pWeakCol.get(), m_pBodyCol.get() };
}

bool GunshipBoss::IsWeakOpen() const
{
	std::shared_ptr<GunshipBossNetState> netState =
		std::dynamic_pointer_cast<GunshipBossNetState>(m_pState);
	bool isVentOpen = false;
	if (netState != nullptr)
	{
		//弱点が開いているか
		isVentOpen = netState->IsVentOpen();
	}

	//nullではなく弱点が開いていたらtrueを返す
	return netState != nullptr && isVentOpen;
}

void GunshipBoss::TakeBulletDamage(const BulletBase& bullet, bool isPodHit)
{
	//当たった場所とポッドの状態でダメージ倍率を変える
	float damageRate = 1.0f;
	//放熱中のポッドに当たったら倍率を上げる
	if (isPodHit && IsWeakOpen())
	{
		damageRate = weak_open_damage_rate;
		//当たった側の弱点でのけぞる
		PlayFlinch(bullet);
	}
	//それ以外で、ダメージが減らされる弾なら倍率を下げる
	else if (bullet.IsDamageReduced())
	{
		damageRate = reduced_damage_rate;
	}

	//受けた弾の攻撃力とダメージの倍率から最終的なダメージを計算
	float finalDamage = static_cast<float>(bullet.GetAttackPower()) * damageRate;
	//ダメージをためておく
	m_storedDamage += finalDamage;
	//今までの受けたダメージの合計も計算
	m_totalHitDamage += finalDamage;

	//ためたダメージの整数部分だけ与える
	int damage = static_cast<int>(m_storedDamage);
	//与えた分を引いて、小数部分は次に持ち越す
	m_storedDamage -= static_cast<float>(damage);
	TakeDamage(damage);
}

bool GunshipBoss::IsFlinching() const
{
	std::shared_ptr<GunshipBossNetState> netState =
		std::dynamic_pointer_cast<GunshipBossNetState>(m_pState);

	//網攻撃中で、のけぞっていたらtrueを返す
	return netState != nullptr && netState->IsFlinching();
}

void GunshipBoss::PlayFlinch(const BulletBase& bullet)
{
	std::shared_ptr<GunshipBossNetState> netState =
		std::dynamic_pointer_cast<GunshipBossNetState>(m_pState);
	if (netState == nullptr) return;

	//弾から左右の弱点までの距離
	Vector3 bulletPos = bullet.GetPos();
	float distLeft = (m_pWeakSphereLeft->GetPos() - bulletPos).Length();
	float distRight = (m_pWeakSphereRight->GetPos() - bulletPos).Length();

	//近い方の弱点でのけぞらせる
	netState->PlayFlinch(distLeft <= distRight);
}

void GunshipBoss::UpdateVentSmoke(const Vector3& weakPosLeft, const Vector3& weakPosRight)
{
	std::shared_ptr<EffectManager> pEffectManager = m_pEffectManager.lock();
	if (pEffectManager == nullptr) return;

	//死亡中ではなく、弱点が出ている間だけ煙を出す
	bool isVentOpen = IsWeakOpen() && !m_isDying;

	//弱点が出たら煙を出し始める
	if (isVentOpen && !m_isVentSmoke)
	{
		m_ventSmokeHandleLeft = pEffectManager->Play(
			ResourceLoader::EffectID::BossVentSmoke, weakPosLeft);
		m_ventSmokeHandleRight = pEffectManager->Play(
			ResourceLoader::EffectID::BossVentSmoke, weakPosRight);
		m_isVentSmoke = true;
	}
	//弱点が閉じたら、出ている煙は自然に消えるように止める
	if (!isVentOpen && m_isVentSmoke)
	{
		pEffectManager->StopEmit(m_ventSmokeHandleLeft);
		pEffectManager->StopEmit(m_ventSmokeHandleRight);
		m_isVentSmoke = false;
	}

	//まだ煙を出したことがなければ位置を合わせない
	if (m_ventSmokeHandleLeft < 0) return;

	//消えるまで煙を弱点の位置に合わせる
	pEffectManager->SetPos(m_ventSmokeHandleLeft, weakPosLeft);
	pEffectManager->SetPos(m_ventSmokeHandleRight, weakPosRight);
}

void GunshipBoss::UpdateLockPoint()
{
	//弱点が出ていない間は顔を狙う
	if (!IsWeakOpen())
	{
		m_lockPoint = LockPoint::Face;
		return;
	}

	//弱点が出ている間は選び直さない
	//(毎フレーム選び直すと、プレイヤーが少し動くだけで左右が入れ替わってしまう)
	if (m_lockPoint != LockPoint::Face) return;

	//弱点が出た瞬間に、プレイヤーに近い方の弱点に決める
	Vector3 playerPos = m_pPlayer.lock()->GetPos();
	float distLeft = (m_pWeakSphereLeft->GetPos() - playerPos).Length();
	float distRight = (m_pWeakSphereRight->GetPos() - playerPos).Length();
	m_lockPoint = LockPoint::WeakRight;
	if (distLeft <= distRight)
	{
		m_lockPoint = LockPoint::WeakLeft;
	}
}

bool GunshipBoss::CanLockOn() const
{
	//登場が終わっていて、死亡待機中でなければロックオン可能
	//(弱点が出ていない間は顔をロックオンする)
	return m_isAppear && !m_isDying;
}

Vector3 GunshipBoss::GetLockablePos() const
{
	//UpdateLockPointで決めた場所を返す
	switch (m_lockPoint)
	{
	case LockPoint::WeakLeft:
		return m_pWeakSphereLeft->GetPos();
	case LockPoint::WeakRight:
		return m_pWeakSphereRight->GetPos();
	default:
		return m_facePos;
	}
}

void GunshipBoss::RecordAttack(AttackType currentAttackType)
{
	//前と同じ攻撃ならm_sameAttackCountをインクリメント
	if (m_prevAttackType == currentAttackType)
	{
		m_sameAttackCount++;
	}
	//違う攻撃なら前の攻撃を入れ替えて回数を1にする
	else
	{
		m_prevAttackType = currentAttackType;
		m_sameAttackCount = 1;
	}
}

void GunshipBoss::TakeDamage(int damage)
{
	// HPを減らす
	m_health -= damage;

	//被弾音を鳴らす
	m_pSoundManager.lock()->Play(SoundManager::SoundType::GunshipBossDamage);

	//弱点に当たった時のみ赤くするエフェクトを出し始める
	StartDamageEffect();

	// HP0以下になったら死亡処理を行う
	if (m_health <= 0 &&
		!m_isDying)
	{
		//死亡待機状態をtrueにする
		m_isDying = true;
		//吸い込まれるときに動き始める位置を覚えておく
		m_deathStartPos = m_pos;

		//死亡アニメーションを1回だけ再生する
		m_pAnimator->Play(death_anim_name, false);

		//死亡エフェクトを出現させる
		m_pEffectManager.lock()->PlayOneShot(
			ResourceLoader::EffectID::Boss2Death, m_pos);
	}
}

void GunshipBoss::UpdateState()
{
	//ステートの更新を呼ぶ
	m_pState->Update();

	//次のステートを取得する
	std::shared_ptr<IGunshipBossState> nextState = m_pState->GetNextState();
	//次のステートがあれば今のステートの終了処理をしてそのステートに切り替える
	if (nextState != nullptr)
	{
		m_pState->Exit();//終了処理
		//次のステートに切り替える
		m_pState = nextState;
		m_pState->Enter();//初期化
	}
}

void GunshipBoss::Draw()
{
	//ジッパーの口に吸い込まれた後は描かない(大きさ0のモデルは描かない)
	if (IsSwallowed()) return;

	//モデルに行列を適用
	ApplyMatrix(m_scale, m_pos, m_rotation, m_modelHandle);

	//シェーダに渡すカメラ情報を更新
	UpdateShaderMatrixData();

	//ResourceLoaderのインスタンスを取得
	const ResourceLoader& resourceLoader = ResourceLoader::GetInstance();
	//法線マップ
	const int normGraphH = resourceLoader.GetGraphic(
		ResourceLoader::GraphicID::Boss2Normal);
	//メタリックマップ
	const int metalicGraphH = resourceLoader.GetGraphic(
		ResourceLoader::GraphicID::Boss2Metallic);
	//エミッションマップ
	int normalEmissionGraphH = resourceLoader.GetGraphic(
		ResourceLoader::GraphicID::Boss2Emission);

	//現在弱点が開いているなら通常とは違うエミッション画像を渡す
	if (IsWeakOpen())
	{
		normalEmissionGraphH = resourceLoader.GetGraphic(
			ResourceLoader::GraphicID::Boss2EmissionVent
		);
	}

	//ハンドルとレジスタ番号をセットで保持しておく
	std::vector<std::pair<int, int>> textures;
	textures.push_back({ ShaderRegister::tex_normal,normGraphH });//法線マップ
	textures.push_back({ ShaderRegister::tex_metalic,metalicGraphH });//メタリックマップ
	textures.push_back({ ShaderRegister::tex_emission,normalEmissionGraphH });//エミッションマップ
	textures.push_back({ ShaderRegister::tex_noise,-1 });//ノイズテクスチャもなし

	//アウトラインの描画(スキンメッシュなのでtrue)
	DrawOutline(true);

	//スキンメッシュ(ボーンで部品を動かす)なのでtrueで描画
	DrawWithLighting(textures, true);

	//ステートごとの描画
	m_pState->Draw();

#ifdef _DEBUG
	if (DebugManager::GetInstance().IsDebugDrawEnabled())
	{
		m_pWeakSphereLeft->Draw(0xff0000);
		m_pWeakSphereRight->Draw(0xff0000);
		//胴体の判定は黄色
		m_pBodyCapsule->Draw(0xffff00);
	}
#endif
}
