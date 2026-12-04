#pragma once
#include <memory>
#include "Manager/ResourceLoader.h"
#include "Game/GameContext.h"

struct Vector3;
class EnemyBase;
class TargetManager;
class CollisionManager;
class EnemyFactory
{
public:
	EnemyFactory(const GameContext& context,
		std::weak_ptr<TargetManager> pTargetManager,
		std::weak_ptr<CollisionManager> pCollisionManager
	);

	~EnemyFactory();

	enum class EnemyType
	{
		None,//種類なし(CSVの文字列が対応表に無かったとき)
		FloatingEnemy,//浮遊敵
		WormEnemy,//ワームエネミー
		RushEnemy,//突進敵
		ButterflyEnemy,//蝶型敵

		Max,//数
	};
	
	std::shared_ptr<EnemyBase> Create(
		const Vector3& pos,
		EnemyType type
	);

private:
	//作る敵に渡す、GameSceneから借りるもの
	GameContext m_context;
	std::weak_ptr<TargetManager> m_pTargetManager;
	std::weak_ptr<CollisionManager> m_pCollisionManager;
};