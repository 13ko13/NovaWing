#pragma once
#include <memory>
#include <vector>
#include <set>
#include <map>

#include "Game/GameObjects/Actors/Character/DamageSource.h"
#include "Game/Collision/ICollider.h"

class GameObject;
class Player;
class BulletManager;
class EnemyBase;
class Rock;
class GameCamera;
class BossBase;
class ICollider;
class BulletCollider;
class Building;
class CollisionManager
{
public:
	CollisionManager(const std::weak_ptr<Player> pPlayer,
		const std::weak_ptr<BulletManager> pBulletManager,
		const std::weak_ptr<GameCamera> pCamera
	);
	~CollisionManager();

	//敵を配列に格納する
	void Register(std::shared_ptr<EnemyBase> pEnemy);
	//岩を配列に格納
	void RegisterRock(std::shared_ptr<Rock> pRock);
	//ビルを配列に格納
	void RegisterBuilding(std::shared_ptr<Building> pBuilding);
	void Update();//更新処理
	//ボスを格納
	void RegisterBoss(std::shared_ptr<BossBase> pBoss);

private:
	//タグごとに分けたコライダーの一覧
	using ColliderMap = std::map<ColliderTag, std::vector<ICollider*>>;

	//このフレームの判定対象のコライダーを、タグごとに集める
	//判定中に解放されないよう、持ち主はkeepAliveに保持する
	void CollectColliders(ColliderMap& colliders, std::vector<std::shared_ptr<GameObject>>& keepAlive);
	//2つのコライダーの配列の、すべての組み合わせを判定する
	void CheckHitBetween(const std::vector<ICollider*>& collidersA, const std::vector<ICollider*>& collidersB);
	//前フレームは当たっていて今フレームは離れたダメージ源を、プレイヤーに伝える
	void NotifyLeftDamageSources();
	//2つのコライダーが当たった時の処理
	void OnHit(ICollider& a, ICollider& b);
	//プレイヤーがダメージを受けるか(同じダメージ源に触れ続けている間は、最初の1回だけ受ける)
	bool TryStartPlayerDamage(const ICollider& opponentCollider);
	//カウンター時のリアクションを開始する
	void StartCounterReaction();
	//敵弾を反射するときの処理
	void ReflectEnemyBullet(BulletCollider& bulletCollider);

  private:
	//プレイヤー
	std::weak_ptr<Player> m_pPlayer;
	//カメラ
	std::weak_ptr<GameCamera> m_pCamera;
	//弾のマネージャー
	std::weak_ptr<BulletManager> m_pBulletManager;
	//敵の配列
	std::vector<std::weak_ptr<EnemyBase>> m_pEnemies;
	//岩の配列
	std::vector<std::weak_ptr<Rock>> m_pRocks;
	//ビルの配列
	std::vector<std::weak_ptr<Building>> m_pBuildings;
	//ボス
	std::weak_ptr<BossBase> m_pBoss;

	//多段ヒット防止用、今フレーム当たっていたダメージ源
	std::set<DamageSource> m_hitSourcesThisFrame;
	//多段ヒット防止用、前フレーム当たっていたダメージ源
	std::set<DamageSource> m_hitSourcesPrevFrame;
};
