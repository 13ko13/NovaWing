#include <map>
#include <algorithm>

#include "CollisionManager.h"
#include "Manager/BulletManager.h"
#include "Game/GameObjects/Bullet/PlayerBullet.h"
#include "Game/GameObjects/Bullet/ChargeBullet.h"
#include "Game/GameObjects/Bullet/EnemyBullet.h"
#include "Character/Player/Player.h"
#include "Game/GameObjects/Actors/Character/Enemy/EnemyBase.h"
#include "Game/GameObjects/Actors/Rock/Rock.h"
#include "Game/GameObjects/Camera/GameCamera.h"
#include "Game/GameObjects/Actors/Character/Enemy/Boss/BossBase.h"
#include "Game/Collision/ICollider.h"
#include "Game/Collision/SphereShape.h"
#include "Game/Collision/EnemyCollider.h"
#include "Game/Collision/RockCollider.h"
#include "Game/Collision/SpiderBossBeamCollider.h"
#include "Game/Collision/GunshipBossNetCollider.h"
#include "Game/GameObjects/Bullet/ReflectedBullet.h"
#include "Game/Collision/BulletCollider.h"
#include "Main/Application.h"
#include "Game/Collision/MeshShape.h"
#include "Game/Collision/BuildingCollider.h"
#include "Game/GameObjects/Actors/Building/Building.h"
#include "Game/Collision/CapsuleShape.h"
#include "Game/GameObjects/Bullet/RocketBullet.h"
#include "Game/GameObjects/Bullet/RocketModel.h"
#include "Game/Collision/BoxShape.h"
#include "Game/Collision/GunshipBossShutterCollider.h"

namespace
{
	//プレイヤーがダメージを食らった時のカメラを揺らす力
	constexpr float shake_power = 18.0f;
	//プレイヤーがダメージを食らった時にどのくらいの時間カメラを揺らすか
	constexpr int shake_frame = 23;
	//ビルの中にプレイヤーが入っているかを判定するための
	//線の長さ
	constexpr float inside_check_length = 100000.0f;

	//判定を行うタグの組み合わせ
	struct TagPair
	{
		ColliderTag a;
		ColliderTag b;
	};
	//上から順に処理する
	//弾は当たると消えるので、ボスのダメージ判定を無敵判定より先に置いてダメージ判定を優先させる
	const TagPair hit_pairs[] =
	{
		{ ColliderTag::PlayerBullet, ColliderTag::Floating },
		{ ColliderTag::PlayerBullet,ColliderTag::RushEnemy },
		{ ColliderTag::ChargeBullet,ColliderTag::RushEnemy },
		{ ColliderTag::ChargeExplosion,ColliderTag::RushEnemy },
		{ ColliderTag::RushEnemy,ColliderTag::Player },
		{ ColliderTag::PlayerBullet,ColliderTag::ButterflyEnemy },
		{ ColliderTag::ChargeBullet,ColliderTag::ButterflyEnemy },
		{ ColliderTag::ChargeExplosion,ColliderTag::ButterflyEnemy },
		{ ColliderTag::PlayerBullet, ColliderTag::Worm },
		{ ColliderTag::EnemyBullet,ColliderTag::Counter },
		{ ColliderTag::EnemyBullet, ColliderTag::Player },
		{ ColliderTag::PlayerBullet, ColliderTag::BossDamage },
		{ ColliderTag::ChargeBullet, ColliderTag::Floating },
		{ ColliderTag::ChargeBullet, ColliderTag::Worm },
		{ ColliderTag::ChargeBullet, ColliderTag::BossDamage },
		{ ColliderTag::ChargeBullet, ColliderTag::BossShield },
		{ ColliderTag::ChargeExplosion, ColliderTag::Floating },
		{ ColliderTag::ChargeExplosion, ColliderTag::Worm },
		{ ColliderTag::PlayerBullet, ColliderTag::BossShield },
		{ ColliderTag::BossBeam, ColliderTag::Counter },
		{ ColliderTag::BossBeamReflect, ColliderTag::BossDamage },
		{ ColliderTag::BossBeamTip, ColliderTag::Counter },
		{ ColliderTag::BossBeam, ColliderTag::Player },
		{ ColliderTag::BossNet, ColliderTag::Player },
		{ ColliderTag::BossShutter, ColliderTag::Player },
		{ ColliderTag::Worm, ColliderTag::Player },
		{ ColliderTag::Rock, ColliderTag::Player },
		{ ColliderTag::Building,ColliderTag::Player },
		{ ColliderTag::ButterflyEnemy,ColliderTag::Building },
		{ ColliderTag::RushEnemy,ColliderTag::Building },
	};

	bool IsHitSphereAndMesh(const SphereShape& sphere, const MeshShape& mesh)
	{
		//当たったポリゴンの数と、ヒット情報の配列を保持する
		MV1_COLL_RESULT_POLY_DIM result = MV1CollCheck_Sphere(
			mesh.GetModelHandle(), -1, sphere.GetPos().ToDxLib(), sphere.GetRadius()
		);
		//当たったポリゴンの数が1以上であれば当たっている
		bool isHit = result.HitNum > 0;
		//情報を消す(メモリにたまるのを防ぐ)
		MV1CollResultPolyDimTerminate(result);

		//中にいるかを判定
		//球の真上に線を伸ばして、板を突き抜けた回数が奇数なら中とする
		Vector3 start = sphere.GetPos();
		Vector3 end = start + Vector3(0.0f, inside_check_length, 0.0f);
		MV1_COLL_RESULT_POLY_DIM line = MV1CollCheck_LineDim(
			mesh.GetModelHandle(), -1, start.ToDxLib(), end.ToDxLib()
		);
		//当たった数が2で割り切れるなら外、割り切れずに1になるなら中にいる
		bool isInside = (line.HitNum % 2) == 1;
		MV1CollResultPolyDimTerminate(line);

		//中にいるか、当たっている最中なら当たっているとする
		return isHit || isInside;
	}

	//2つの形状が重なっているか
	bool IsHitShape(const ColliderShape& shapeA, const ColliderShape& shapeB)
	{
		//球とそれ以外の組み合わせは、球が先になるよう入れ替える
		//(A,Bの順序違いの分岐を書かなくて済む)
		if (shapeA.GetShape() != Shape::Sphere && shapeB.GetShape() == Shape::Sphere)
		{
			return IsHitShape(shapeB, shapeA);
		}
		//球が絡まない組み合わせは判定しない
		if (shapeA.GetShape() != Shape::Sphere) return false;

		const SphereShape& sphere = static_cast<const SphereShape&>(shapeA);
		switch (shapeB.GetShape())
		{
		case Shape::Sphere:
			return sphere.HitCollision(static_cast<const SphereShape&>(shapeB));
		case Shape::Mesh:
			return IsHitSphereAndMesh(sphere, static_cast<const MeshShape&>(shapeB));
		case Shape::Capsule:
			return static_cast<const CapsuleShape&>(shapeB).HitCollision(sphere);
		case Shape::Box:
			return static_cast<const BoxShape&>(shapeB).HitCollision(sphere);
		default:
			return false;
		}
	}

	//2つのコライダーの形状のどれかが重なっているか
	bool IsHit(const ICollider& a, const ICollider& b)
	{
		std::vector<std::shared_ptr<ColliderShape>> shapesA = a.GetCollision();
		std::vector<std::shared_ptr<ColliderShape>> shapesB = b.GetCollision();
		for (const std::shared_ptr<ColliderShape>& shapeA : shapesA)
		{
			for (const std::shared_ptr<ColliderShape>& shapeB : shapesB)
			{
				if (IsHitShape(*shapeA, *shapeB)) return true;
			}
		}
		return false;
	}

	//2つのコライダーのタグが、指定した組み合わせか(順序は問わない)
	bool IsTagPair(const ICollider& colliderA, const ICollider& colliderB, ColliderTag tagX, ColliderTag tagY)
	{
		return (colliderA.GetTag() == tagX && colliderB.GetTag() == tagY) ||
			(colliderA.GetTag() == tagY && colliderB.GetTag() == tagX);
	}

	//weak_ptrの配列から、まだ生きているものだけに処理を行う
	//取り出したものは、判定中に解放されないようkeepAliveに入れておく
	template <class ObjectType, class ActionType>
	void ForEachAlive(const std::vector<std::weak_ptr<ObjectType>>& weakObjects,
		std::vector<std::shared_ptr<GameObject>>& keepAlive, ActionType action)
	{
		for (const std::weak_ptr<ObjectType>& weakObject : weakObjects)
		{
			std::shared_ptr<ObjectType> pObject = weakObject.lock();
			if (!pObject) continue;
			keepAlive.push_back(pObject);
			action(*pObject);
		}
	}

	//触れ続けている間は1回しかダメージを与えない相手なら、そのダメージ源の情報を作る
	bool TryGetDamageSource(const ICollider& collider, DamageSource& outSource)
	{
		//タグで相手の具体的な型が決まるのでstatic_castしてよい
		switch (collider.GetTag())
		{
		case ColliderTag::Rock:
			outSource = { DamageSourceType::Rock, static_cast<const RockCollider&>(collider).GetOwnerID() };
			return true;
		case ColliderTag::Worm:
			outSource = { DamageSourceType::Worm, static_cast<const EnemyCollider&>(collider).GetOwnerID() };
			return true;
		case ColliderTag::BossBeam:
			outSource = { DamageSourceType::Beam, static_cast<const SpiderBossBeamCollider&>(collider).GetOwnerID() };
			return true;
		case ColliderTag::BossNet:
			outSource = { DamageSourceType::Net, static_cast<const GunshipBossNetCollider&>(collider).GetOwnerID() };
			return true;
		case ColliderTag::Building:
			outSource = { DamageSourceType::Building,static_cast<const BuildingCollider&>(collider).GetOwnerID() };
			return true;
		case ColliderTag::RushEnemy:
			outSource = { DamageSourceType::RushEnemy,static_cast<const EnemyCollider&>(collider).GetOwnerID() };
			return true;
		case ColliderTag::BossShutter:
			outSource = { DamageSourceType::Shutter,static_cast<const GunshipBossShutterCollider&>(collider).GetOwnerID() };
			return true;
		default:
			return false;
		}
	}

	//カウンター中のスローの速さ
	constexpr float counter_slow_scale = 0.2f;
	//カウンター中のスローの長さ
	constexpr float counter_slow_frame = 60;
	//カウンター中のカメラの揺れの強さ
	constexpr float counter_shake_power = 5.0f;
	//カウンター中の揺れの長さ
	constexpr float counter_shake_frame = 12;
}

CollisionManager::CollisionManager(
	const std::weak_ptr<Player> pPlayer,
	const std::weak_ptr<BulletManager> pBulletManager,
	const std::weak_ptr<GameCamera> pCamera) :
	m_pPlayer(pPlayer),
	m_pBulletManager(pBulletManager),
	m_pCamera(pCamera)
{

}

CollisionManager::~CollisionManager()
{

}

void CollisionManager::Register(std::shared_ptr<EnemyBase> pEnemy)
{
	m_pEnemies.push_back(pEnemy);
}

void CollisionManager::RegisterRock(std::shared_ptr<Rock> pRock)
{
	//渡された岩を配列として管理する
	m_pRocks.push_back(pRock);
}

void CollisionManager::RegisterBuilding(std::shared_ptr<Building> pBuilding)
{
	//渡された岩を配列として管理する
	m_pBuildings.push_back(pBuilding);
}

void CollisionManager::Update()
{
	//判定中にオブジェクトが解放されないよう、このフレームの間shared_ptrで保持しておく
	std::vector<std::shared_ptr<GameObject>> keepAlive;
	//タグごとにコライダーを分けて持つ
	ColliderMap colliders;
	CollectColliders(colliders, keepAlive);

	//決められた組み合わせだけ判定する
	for (const TagPair& pair : hit_pairs)
	{
		CheckHitBetween(colliders[pair.a], colliders[pair.b]);
	}

	NotifyLeftDamageSources();

	//死んでいる敵は配列から消す
	std::erase_if(m_pEnemies,
		[](const std::weak_ptr<EnemyBase>& weakEnemy)
		{
			return weakEnemy.expired();
		});
}

void CollisionManager::RegisterBoss(std::shared_ptr<BossBase> pBoss)
{
	m_pBoss = pBoss;
}

void CollisionManager::CollectColliders(ColliderMap& colliders, std::vector<std::shared_ptr<GameObject>>& keepAlive)
{
	//shared_ptrに変換
	std::shared_ptr<BulletManager> pBulletManager = m_pBulletManager.lock();
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();
	std::shared_ptr<BossBase> pBoss = m_pBoss.lock();

	auto addCollider = [&colliders](ICollider& collider)
		{
			colliders[collider.GetTag()].push_back(&collider);
		};
	//1体が複数のコライダーを持つ敵のコライダーを、すべて登録する
	auto addEnemyColliders = [&addCollider](EnemyBase& enemy)
		{
			for (ICollider* pCollider : enemy.GetColliders())
			{
				addCollider(*pCollider);
			}
		};

	//プレイヤー
	keepAlive.push_back(pPlayer);
	addCollider(pPlayer->GetHitCollider());
	//プレイヤーのカウンター判定
	addCollider(pPlayer->GetCounterCollider());

	//弾
	ForEachAlive(pBulletManager->GetPlayerBullets(), keepAlive,
		[&addCollider](PlayerBullet& bullet)
		{
			addCollider(bullet.GetCollider());
		});
	ForEachAlive(pBulletManager->GetChargeBullets(), keepAlive,
		[&addCollider](ChargeBullet& bullet)
		{
			addCollider(bullet.GetCollider());
			//爆発のコライダーも登録
			addCollider(bullet.GetExplosionCollider());
		});
	ForEachAlive(pBulletManager->GetEnemyBullets(), keepAlive,
		[&addCollider](EnemyBullet& bullet)
		{
			addCollider(bullet.GetCollider());
		});
	ForEachAlive(pBulletManager->GetReflectedBullets(), keepAlive,
		[&addCollider](ReflectedBullet& bullet)
		{
			addCollider(bullet.GetCollider());
		});

	//敵
	ForEachAlive(m_pEnemies, keepAlive, addEnemyColliders);
	//ボスがいたらボスのコライダーを追加
	if (pBoss)
	{
		keepAlive.push_back(pBoss);
		addEnemyColliders(*pBoss);
	}

	//岩
	ForEachAlive(m_pRocks, keepAlive,
		[&addCollider](Rock& rock)
		{
			addCollider(rock.GetCollider());
		});
	//ビル
	ForEachAlive(m_pBuildings, keepAlive,
		[&addCollider](Building& building)
		{
			addCollider(building.GetCollider());
		});
}

void CollisionManager::CheckHitBetween(const std::vector<ICollider*>& collidersA, const std::vector<ICollider*>& collidersB)
{
	for (ICollider* pColliderA : collidersA)
	{
		for (ICollider* pColliderB : collidersB)
		{
			//当たって消えた弾などは、同じフレームでも以降は判定しない
			if (!pColliderA->IsCollisionActive() || !pColliderB->IsCollisionActive()) continue;
			if (!IsHit(*pColliderA, *pColliderB)) continue;

			OnHit(*pColliderA, *pColliderB);
		}
	}
}

void CollisionManager::NotifyLeftDamageSources()
{
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();

	//前フレームは当たっていて今フレームは当たっていないダメージ源は、離れたことを記録する
	for (const DamageSource& source : m_hitSourcesPrevFrame)
	{
		if (m_hitSourcesThisFrame.contains(source)) continue;

		pPlayer->OnLeaveDamaging(source);
	}
	m_hitSourcesPrevFrame = m_hitSourcesThisFrame;
	m_hitSourcesThisFrame.clear();
}

void CollisionManager::OnHit(ICollider& a, ICollider& b)
{
	if (IsTagPair(a, b, ColliderTag::Counter, ColliderTag::EnemyBullet))
	{
		//カウンターが敵弾を跳ね返した場合は専用処理を行う
		//タグが敵弾の方のコライダーを、敵弾反射の関数に渡す
		ICollider& bulletCollider = (a.GetTag() == ColliderTag::EnemyBullet) ? a : b;
		ReflectEnemyBullet(static_cast<BulletCollider&>(bulletCollider));
		//カウンター成功時のリアクション
		StartCounterReaction();
	}
	else if (IsTagPair(a, b, ColliderTag::Counter, ColliderTag::BossBeamTip))
	{
		//カウンターがボスのビームを跳ね返した場合は、スローと揺れを起こす
		//(跳ね返す処理はOnCollisionで行う)
		StartCounterReaction();
	}

	//判定の組み合わせ上、プレイヤーが関わる衝突はすべてプレイヤーの被弾
	bool isPlayerHit = a.GetTag() == ColliderTag::Player || b.GetTag() == ColliderTag::Player;
	if (isPlayerHit)
	{
		//プレイヤーでない方がダメージ源。多段ヒットなら処理を行わない
		ICollider& opponentCollider = (a.GetTag() == ColliderTag::Player) ? b : a;
		if (!TryStartPlayerDamage(opponentCollider)) return;
	}

	//お互いの反応はそれぞれのコライダーに任せる
	a.OnCollision(b);
	b.OnCollision(a);

	if (isPlayerHit)
	{
		//カメラを揺らす
		m_pCamera.lock()->OnShake(shake_power, shake_frame);
	}
}

bool CollisionManager::TryStartPlayerDamage(const ICollider& opponentCollider)
{
	//触れ続けている間は1回しかダメージを与えない相手でなければ、毎回ダメージを受ける
	DamageSource damageSource;
	if (!TryGetDamageSource(opponentCollider, damageSource)) return true;

	//当たったことを記録
	m_hitSourcesThisFrame.insert(damageSource);

	//既にこのダメージ源に当たっている場合はダメージを受けない
	std::shared_ptr<Player> pPlayer = m_pPlayer.lock();
	if (pPlayer->IsTakingDamageFrom(damageSource)) return false;
	pPlayer->StartTakingDamage(damageSource);
	return true;
}

void CollisionManager::StartCounterReaction()
{
	//スローにする
	Application::GetInstance().StartSlow(counter_slow_scale, static_cast<int>(counter_slow_frame));
	//カメラを揺らす
	m_pCamera.lock()->OnShake(counter_shake_power, static_cast<int>(counter_shake_frame));

	//カウンター成功の音と、スローの音を鳴らす
	std::shared_ptr<SoundManager> pSoundManager = m_pPlayer.lock()->GetSoundManager().lock();
	pSoundManager->Play(SoundManager::SoundType::CounterSuccess);
	pSoundManager->Play(SoundManager::SoundType::CounterSlow);
}

void CollisionManager::ReflectEnemyBullet(BulletCollider& bulletCollider)
{
	//実体は敵弾なのでキャストする
	EnemyBullet* pEnemyBullet = dynamic_cast<EnemyBullet*>(&bulletCollider.GetOwner());
	//仮に敵弾じゃない場合は処理を行わない
	if (pEnemyBullet == nullptr) return;

	//発射元の敵を取得できなければ反射しない
	std::shared_ptr<EnemyBase> pShooter = pEnemyBullet->GetShooter().lock();
	if (pShooter == nullptr) return;

	//現在位置から発射元の敵への方向を反射方向とする
	Vector3 pos = pEnemyBullet->GetPos();
	Vector3 toShooterDir = (pShooter->GetPos() - pos).Normalized();
	//跳ね返したときの速度
	//弾によって速度は変わる
	float speed = pEnemyBullet->GetReflectSpeed();

	//反射弾用の情報を入れる
	ReflectedBullet::ReflectBulletData data;
	data.pos = pos;
	data.vel = toShooterDir * speed;
	data.attackPower = pEnemyBullet->GetReflectAttackPower();
	data.pTarget = pShooter;
	data.homingStrength = 1.0f;
	data.pCamera = m_pCamera;
	data.isDamageReduced = pEnemyBullet->IsDamageReduced();
	data.hitEffectID = pEnemyBullet->GetHitEffectID();

	//その弾がロケットだった場合はモデルが必要なのでモデルを入れる
	RocketBullet* pRocket = dynamic_cast<RocketBullet*>(pEnemyBullet);
	if (pRocket)
	{
		data.pModel = std::make_shared<RocketModel>(m_pCamera);
	}

	//弾の管理者に反射用の弾を生み出させる
	m_pBulletManager.lock()->CreateReflectedBullet(data);
}
