#include "EnemyFactory.h"
#include "Game/GameObjects/Actors/Character/Enemy/FloatingEnemy/FloatingEnemy.h"
#include "Game/GameObjects/Actors/Character/Enemy/WormEnemy/WormEnemy.h"
#include "Game/GameObjects/Actors/Character/Enemy/RushEnemy/RushEnemy.h"
#include "Game/GameObjects/Actors/Character/Player/Player.h"
#include "Game/GameObjects/Camera/CameraBase.h"
#include "Manager/TargetManager.h"
#include "Manager/CollisionManager.h"
#include "Game/GameObjects/Actors/Character/Enemy/ButterflyEnemy/ButterflyEnemy.h"

namespace
{
	//ワームの胴体の数
	constexpr int worm_segment_num = 5;
}

EnemyFactory::EnemyFactory(
	const GameContext& context,
	std::weak_ptr<TargetManager> pTargetManager,
	std::weak_ptr<CollisionManager> pCollisionManager) :
	m_context(context),
	m_pTargetManager(pTargetManager),
	m_pCollisionManager(pCollisionManager)
{
}

EnemyFactory::~EnemyFactory()
{
	//処理なし
}

std::shared_ptr<EnemyBase> EnemyFactory::Create(
	const Vector3& pos, EnemyType type)
{
	switch (type)
	{
		//エネミーの種類ごとに生成
	case EnemyType::FloatingEnemy://浮遊敵
	{
		std::shared_ptr<FloatingEnemy> pFloating = std::make_shared<FloatingEnemy>(
			m_context,
			ResourceLoader::ModelID::FloatingEnemy,
			pos
		);
		pFloating->Init();//初期化
		//ターゲットマネージャーと当たり判定マネージャーに登録
		if (m_pTargetManager.lock() != nullptr)
		{
			m_pTargetManager.lock()->Register(pFloating);
		}
		if (m_pCollisionManager.lock() != nullptr)
		{
			m_pCollisionManager.lock()->Register(pFloating);
		}

		return pFloating;
	}
	break;
	case EnemyType::WormEnemy://ワーム
	{
		//ワームに必要なデータ
		WormEnemy::WormEnemyData data;
		//動き出す位置は関係なくすぐ動き始める
		if (m_context.pPlayer.lock() != nullptr)
		{
			data.activatePlayerZ = m_context.pPlayer.lock()->GetPos().z;
		}
		else
		{
			data.activatePlayerZ = 0.0f;
		}
		data.direction = -1.0f;//手前に向かう
		data.modelID = ResourceLoader::ModelID::WormHead;
		data.pos = pos;
		data.segmentCount = worm_segment_num;

		std::shared_ptr<WormEnemy> pWorm = std::make_shared<WormEnemy>(
			m_context,
			data
		);
		pWorm->Init();//初期化
		//ターゲットマネージャーと当たり判定マネージャーに登録
		if (m_pTargetManager.lock() != nullptr)
		{
			m_pTargetManager.lock()->Register(pWorm);
		}
		if (m_pCollisionManager.lock() != nullptr)
		{
			m_pCollisionManager.lock()->Register(pWorm);
		}

		return pWorm;
	}
	break;

	case EnemyType::RushEnemy:
	{
		//突進する敵に必要な情報を詰める
		RushEnemy::RushEnemyData rushEnemyData;
		rushEnemyData.modelID = ResourceLoader::ModelID::RushEnemy;
		rushEnemyData.context = m_context;
		rushEnemyData.pos = pos;
	
		//突進する敵に情報を渡して生成
		std::shared_ptr<RushEnemy> pRushEnemy = std::make_shared<RushEnemy>(rushEnemyData);
		//初期化
		pRushEnemy->Init();
		//ターゲットマネージャーと当たり判定マネージャーに登録
		if (m_pTargetManager.lock() != nullptr)
		{
			m_pTargetManager.lock()->Register(pRushEnemy);
		}
		if (m_pCollisionManager.lock() != nullptr)
		{
			m_pCollisionManager.lock()->Register(pRushEnemy);
		}
		//この突進敵のポインタを返す
		return pRushEnemy;
	}

	case EnemyType::ButterflyEnemy:
	{
		//蝶型の敵に必要な情報を詰める
		ButterflyEnemy::ButterflyEnemyData butterflyEnemyData;
		butterflyEnemyData.modelID = ResourceLoader::ModelID::ButterflyEnemy;
		butterflyEnemyData.context = m_context;
		butterflyEnemyData.pos = pos;

		//蝶型の敵に情報を渡して生成
		std::shared_ptr<ButterflyEnemy> pButterflyEnemy = std::make_shared<ButterflyEnemy>(butterflyEnemyData);
		//初期化
		pButterflyEnemy->Init();
		//ターゲットマネージャーと当たり判定マネージャーに登録
		if (m_pTargetManager.lock() != nullptr)
		{
			m_pTargetManager.lock()->Register(pButterflyEnemy);
		}
		if (m_pCollisionManager.lock() != nullptr)
		{
			m_pCollisionManager.lock()->Register(pButterflyEnemy);
		}
		return pButterflyEnemy;
	}

	default:
		return nullptr;
	}
	return nullptr;
}
