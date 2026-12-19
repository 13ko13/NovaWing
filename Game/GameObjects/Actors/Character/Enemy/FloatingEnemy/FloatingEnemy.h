#pragma once
#include "Manager/ResourceLoader.h"
#include "Game/Collision/SphereShape.h"
#include "Game/Collision/EnemyCollider.h"
#include "Utility/ModelAnimator.h"
#include "Game/GameObjects/Actors/Character/Enemy/EnemyBase.h"

class Player;
class IFloatingEnemyState;
class BulletManager;
class CameraBase;
class SoundManager;
class EffectManager;
class FloatingEnemy : public EnemyBase
{
public:
	FloatingEnemy(const GameContext& context,
		const ResourceLoader::ModelID Id,
		const Vector3& pos);
	~FloatingEnemy();

	//初期化処理
	void OnInit() override;
	//更新処理
	void Update() override;
	//描画
	void Draw() override;
	//ダメージを受ける

	//当たり判定を返す
	std::vector<std::shared_ptr<SphereShape>> GetCollisionSpheres() const override;
	//当たり判定インターフェースを返す
	std::vector<ICollider*> GetColliders() override { return { &m_collider }; }

	//弾の管理者を取得する
	std::shared_ptr<BulletManager> GetBulletManager() const;

	//アニメーターを取得
	//返り値の型をshared_ptrにすると
	//他のクラス(State)が呼び出すたびに
	//参照カウントが増えてModelAnimatorの
	//所有者の1人になってしまうため参照でポインタを返す
	ModelAnimator& GetAnimator() { return *m_pAnimator; }


	//サウンドマネージャー取得
	std::weak_ptr<SoundManager> GetSoundManager() const { return m_pSoundManager; }

	//カメラを取得
	std::weak_ptr<CameraBase> GetCamera() const { return m_pCamera; }

	//隠すかどうかを設定する
	//隠している間は描画・ロックオン・当たり判定をしない
	void SetHidden(bool isHidden) { m_isHidden = isHidden; }
	//ロックオンできるか(隠している間はできない)
	bool CanLockOn() const override { return !m_isHidden; }

private:
	//敵の描画(シェーダ適応も含めた)
	void DrawEnemy();

private:
	std::shared_ptr<IFloatingEnemyState> m_pState;//ステート

	std::shared_ptr<SphereShape> m_colSphere = std::make_shared<SphereShape>();//当たり判定(球)

	//アニメーター
	std::shared_ptr<ModelAnimator> m_pAnimator;



	//当たり判定インターフェース
	EnemyCollider m_collider;

	//隠しているか(画面の外から入ってくる前)
	bool m_isHidden = false;
};