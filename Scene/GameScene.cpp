#define NOMINMAX

#include <DxLib.h>
#include <cassert>
#include <string>
#include <cmath>
#include <algorithm>
#include <EffekseerForDXLib.h>

#include "../Game/GameObjects/Actors/Actor.h"
#include "../Game/GameObjects/Actors/Character/Character.h"
#include "../Game/GameObjects/Actors/Character/Player/Player.h"
#include "GameScene.h"
#include "SceneID.h"
#include "../Manager/InputManager.h"
#include "../Manager/DebugManager.h"
#include "SceneController.h"
#include "../Main/Application.h"
#include "../Manager/BulletManager.h"
#include "../Game/GameObjects/Camera/GameCamera.h"
#include "../Manager/GameObjectManager.h"
#include "../Manager/ResourceLoader.h"
#include "Character/Enemy/FloatingEnemy/FloatingEnemy.h"
#include "Character/Enemy/WormEnemy/WormEnemy.h"
#include "Game/GameObjects/Actors/Character/Enemy/EnemyBase.h"
#include "Manager/CollisionManager.h"
#include "Scene/GameoverScene.h"
#include "Manager/TargetManager.h"
#include "Manager/UIManager.h"
#include "Game/UI/ReticleUI.h"
#include "Manager/WaterManager.h"
#include "Game/BackGround/SkyBox.h"
#include "Game/GameObjects/Actors/Rock/Rock.h"
#include "Manager/WaterRevealManager.h"
#include "Rock/RockDataSetter.h"
#include "Building/BuildingDataSetter.h"
#include "Building/Building.h"
#include "Game/GameObjects/Actors/Scenery/Scenery.h"
#include "Game/GameObjects/Actors/Scenery/SceneryDataSetter.h"
#include "Game/GameObjects/Actors/Character/Enemy/FloatingEnemy/FloatingEnemyDataSetter.h"
#include "Stage/Stage.h"
#include "Game/GameObjects/Actors/Character/Enemy/WormEnemy/WormEnemyDataSetter.h"
#include "Scene/ClearScene.h"
#include "Game/UI/PlayerHPGaugeUI.h"
#include "Game/GameObjects/Actors/Character/Enemy/Boss/BossBase.h"
#include "Game/GameObjects/Actors/Character/Enemy/Boss/SpiderBoss/SpiderBoss.h"
#include "Game/GameObjects/Actors/Character/Enemy/Boss/SpiderBoss/SpiderBossDataSetter.h"
#include "Game/GameObjects/Actors/Character/Enemy/EnemyFactory.h"
#include "Game/UI/BossHPGaugeUI.h"
#include "Manager/LightingManager.h"
#include "Constants/Game.h"
#include "Manager/SoundManager.h"
#include "Manager/EffectManager.h"
#include "Game/UI/SpecialGaugeUI.h"
#include "Game/UI/WarningUI.h"
#include "PauseScene.h"
#include "Manager/TutorialController.h"
#include "Constants/StageConfig.h"
#include "Manager/EnemySpawner.h"
#include "Game/GameObjects/Actors/Character/Enemy/TurretEnemy/TurretEnemyDataSetter.h"
#include "ShaderEffect/BoostingEffect.h"
#include "Game/GameObjects/Actors/Character/Enemy/Boss/GunshipBoss/GunshipBossDataSetter.h"
#include "Game/GameObjects/Actors/Character/Enemy/Boss/GunshipBoss/GunshipBoss.h"
#include "ShaderEffect/WaterDropEffect.h"
#include "ShaderEffect/OutlineRenderer.h"
#ifdef _DEBUG
#include "DebugTools/DebugUI/DebugUI.h"
#endif

namespace
{
	//グリッドのサイズ
	const Vector3 grid_size = { 1400.0f, 0.0f, 1400.0f };

	//1秒あたりのフレーム数
	constexpr int frame_per_second = 60;

	//地震のような強く長い揺れ
	//ボス登場時のカメラを揺らす力
	constexpr float boss_appear_shake_power = 7.0f;
	//ボス登場時のカメラを揺らす時間(この間WARNINGを出す)
	constexpr int boss_appear_shake_frame = 60 * 3;

	//ボスへのズームの速度
	constexpr float boss_zoom_speed = 0.04f;
	//ボスへのターゲットオフセットY
	constexpr float boss_target_offset_y = 1500.0f;

	//ムービーの最後の位置へ1フレームで移すためのズーム速度
	constexpr float boss_appear_zoom_speed = 1.0f;
	//ステージ1のボス死亡のズーム時に保たせる最低限の距離
	const float boss_death_zoom_limit_stage1 = 3000.0f;
	//ステージ2のボス死亡のズーム時に保たせる最低限の距離
	//(死亡エフェクトの横幅はジッパーの引き手まで含めて約-3550〜+4350。
	//縦の視野角90°・16:9なら、距離3000で画面の横は±5333まで映る)
	const float boss_death_zoom_limit_stage2 = 3000.0f;
	//ステージ2のボス死亡時の注視点の高さ(ボスの位置から上)
	//死亡エフェクトの真ん中(ボスの位置から上250)に合わせて、エフェクトとボスを画面の真ん中に映す
	constexpr float boss_death_target_offset_y_stage2 = 250.0f;

	//地震音のフェードアウトにかける時間
	constexpr float boss_quake_fade_out_time = 30.0f;
	//WARNINGの音のフェードアウトにかける時間
	constexpr float warning_se_fade_out_time = 15.0f;

	//ボス死亡待機状態になった時のBGMのフェードアウトにかける時間
	constexpr float boss_death_bgm_fade_out_time = 30.0f;
}

GameScene::GameScene(SceneController& controller, int stageNo) :
	Scene(controller),
	m_frame(0)
{
	//BulletManagerは先に生成しておかないとプレイヤーが生成できないので
	//コンストラクタで生成しておく
	//BulletManagerにEffectManagerとSoundManagerを渡すので、その2つはBulletManagerより先に生成する
	m_pEffectManager = std::make_shared<EffectManager>();
	m_pSoundManager = std::make_shared<SoundManager>();
	m_pBulletManager = std::make_shared<BulletManager>(m_pEffectManager, m_pSoundManager);

	//ステージ設定用のクラスのインスタンスを生成
	m_pStageConfig = std::make_unique<StageConfig>(stageNo);
}

GameScene::~GameScene()
{
#ifdef _DEBUG
	//登録したデバッグ項目は、このシーンのオブジェクトを参照しているので解除する
	DebugUI::GetInstance().RemoveOwner(this);
#endif
}

void GameScene::Init()
{
	//タイムスケールのリセットを行う
	Application::GetInstance().ResetTimeScale();

	//ゲームオブジェクトマネージャーの初期化
	GameObjectManager::GetInstance().ClearAll();

	//カリングの設定
	SetUseBackCulling(true);

	//リソースローダーのインスタンス
	ResourceLoader& resourceL = ResourceLoader::GetInstance();

	//サウンドマネージャーの初期化
	m_pSoundManager->Init();

	//ゲームBGMを鳴らす
	m_pSoundManager->Play(SoundManager::SoundType::GameBGM, true);

	//アウトラインの初期化(プレイヤーに渡すので先に生成する)
	m_pOutlineRenderer = std::make_shared<OutlineRenderer>();

	//キャラクターたちに貸すものをまとめる
	//プレイヤーとカメラはまだ生成されていないので、生成した後に入れる
	m_context.pBulletManager = m_pBulletManager;
	m_context.pSoundManager = m_pSoundManager;
	m_context.pEffectManager = m_pEffectManager;
	m_context.pOutlineRenderer = m_pOutlineRenderer;

	//プレイヤーを生成
	//カメラはまだ空なので、生成した後にSetCameraでセットする
	m_pPlayer = std::make_shared<Player>(
		m_context,
		ResourceLoader::ModelID::Player,
		m_pStageConfig->HasSea());

	//Initでターゲットマネージャーを必要とするので先に生成しておく
	//ターゲットマネージャーの初期化
	m_pTargetManager = std::make_shared<TargetManager>(m_pPlayer);

	//プレイヤーにターゲットマネージャーをセットする
	m_pPlayer->SetTargetManager(m_pTargetManager);

	//プレイヤーの初期化処理
	m_pPlayer->Init();

	//カメラへのポインタを確保
	m_pCamera = std::make_shared<GameCamera>(m_pPlayer);
	//カメラの初期化処理
	m_pCamera->Init();
	//カメラを生成したのでプレイヤーにカメラをセットする
	m_pPlayer->SetCamera(m_pCamera);

	//プレイヤーとカメラができたので、貸すものに入れる(これ以降に生成する敵はカメラありで作られる)
	m_context.pPlayer = m_pPlayer;
	m_context.pCamera = m_pCamera;

	//当たり判定マネージャーの初期化
	m_pCollisionManager = std::make_shared<CollisionManager>(
		m_pPlayer, m_pBulletManager, m_pCamera);

	//敵生産工場の初期化
	m_pEnemyFactory = std::make_shared<EnemyFactory>(
		m_context,
		m_pTargetManager,
		m_pCollisionManager
	);

	//敵出現管理の初期化
	m_pEnemySpawner = std::make_unique<EnemySpawner>(m_pPlayer, m_pEnemyFactory);

	//UIManagerの初期化
	m_pUIManager = std::make_shared<UIManager>();
	m_pUIManager->Register(std::make_shared<ReticleUI>(m_pTargetManager, m_pPlayer));
	m_pUIManager->Register(std::make_shared<PlayerHPGaugeUI>(m_pPlayer));
	m_pUIManager->Register(std::make_shared<SpecialGaugeUI>(m_pPlayer));
	//ボス登場前のWARNINGは、GameSceneから表示を開始するのでポインタを持っておく
	m_pWarningUI = std::make_shared<WarningUI>();
	m_pUIManager->Register(m_pWarningUI);

	//水ありの時のみの処理
	if (m_pStageConfig->HasSea())
	{
		//水マネージャーの初期化
		m_pWaterManager = std::make_shared<WaterManager>(m_pCamera);
		m_pWaterManager->Init();
		//ステージの初期化
		m_pStage = std::make_shared<Stage>(ResourceLoader::ModelID::Stage,
		m_pCamera);
		m_pStage->Init();
	}

	//スカイボックスの初期化
	//雨が降るステージであれば曇りのスカイボックスにする
	if (m_pStageConfig->IsRainStage())
	{
		m_pSkyBox = std::make_shared<SkyBox>(
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxCloudyFront),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxCloudyBack),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxCloudyLeft),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxCloudyRight),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxCloudyUp),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxCloudyBottom)
		);
	}
	else
	{
		m_pSkyBox = std::make_shared<SkyBox>(
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxFront),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxBack),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxLeft),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxRight),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxUp),
			resourceL.GetGraphic(ResourceLoader::GraphicID::SkyBoxBottom)
		);
	}

	//雨のステージの時だけ雨を降らせる
	if (m_pStageConfig->IsRainStage())
	{
		//エフェクトの再生を依頼する
		m_rainEffectHandle = m_pEffectManager->Play(ResourceLoader::EffectID::Rain, m_pCamera->GetPos());
		//雨の音をループで鳴らす
		m_pSoundManager->Play(SoundManager::SoundType::Rain, true);
	}

	//ブーストエフェクトの初期化
	m_pBoostingEffect = std::make_unique<BoostingEffect>();
	//水滴エフェクトの初期化
	m_pWaterDropEffect = std::make_unique<WaterDropEffect>();

	//景色の生成&初期化(位置はステージのオフセットに関係なく固定)
	m_pSceneries = SceneryDataSetter::CreateScenery(m_pCamera, m_pStageConfig->GetCSVFolderName());
	for (std::shared_ptr<Scenery> pScenery : m_pSceneries)
	{
		pScenery->Init();
	}

	// ライトの方向ベクトルをセットする
	LightingManager::GetInstance().SetLightDirection(Game::light_direction);

	//チュートリアルがある場合のみコントローラーの初期化
	if (m_pStageConfig->HasTutorial())
	{
		m_pTutorialController = std::make_shared<TutorialController>(m_pPlayer, m_controller, m_pUIManager, m_pEnemyFactory, m_pStageConfig->GetCSVFolderName());
	}

#ifdef _DEBUG
	//デバッグ用ウィンドウに、このシーンで使う項目を登録する
	RegisterDebugItems();
#endif
}

void GameScene::CreateStageObjects(float offsetZ)
{
	//浮遊エネミーの初期化
	//データの数分のエネミーを作成
	std::vector<std::shared_ptr<EnemyBase>> floatingEnemies = FloatingEnemyDataSetter::CreateEnemy(
		m_context,
		offsetZ,
		m_pStageConfig->GetCSVFolderName()
	);
	//それぞれの初期化
	for (std::shared_ptr<EnemyBase> pEnemy : floatingEnemies)
	{
		pEnemy->Init();
		//衝突判定マネージャーに敵を登録する
		m_pCollisionManager->Register(pEnemy);
		//ターゲットマネージャーにエネミーを登録する
		m_pTargetManager->Register(pEnemy);
		//生存を保持するための配列に格納
		m_pEnemies.push_back(pEnemy);
	}

	//ワームエネミーの初期化
	std::vector<std::shared_ptr<EnemyBase>> wormEnemies = WormEnemyDataSetter::CreateEnemy(
		m_context,
		offsetZ,
		m_pStageConfig->GetCSVFolderName()
	);
	for (std::shared_ptr<EnemyBase> pEnemy : wormEnemies)
	{
		pEnemy->Init();
		//衝突判定マネージャーに敵を登録する
		m_pCollisionManager->Register(pEnemy);
		//ターゲットマネージャーにエネミーを登録する
		m_pTargetManager->Register(pEnemy);
		//生存を保持するための配列に格納
		m_pEnemies.push_back(pEnemy);
	}
	//固定砲台の敵の初期化
	std::vector<std::shared_ptr<EnemyBase>> turretEnemys = TurretEnemyDataSetter::CreateEnemy(
		m_context,
		offsetZ,
		m_pStageConfig->GetCSVFolderName()
	);
	for (std::shared_ptr<EnemyBase> pEnemy : turretEnemys)
	{
		pEnemy->Init();
		//衝突判定マネージャーに敵を登録する
		m_pCollisionManager->Register(pEnemy);
		//ターゲットマネージャーにエネミーを登録する
		m_pTargetManager->Register(pEnemy);
		//生存を保持するための配列に格納
		m_pEnemies.push_back(pEnemy);
	}

	//突進する敵の出現予定を読み込む
	m_pEnemySpawner->LoadEnemy(
		m_pStageConfig->GetCSVFolderName(),
		L"RushEnemy", EnemyFactory::EnemyType::RushEnemy,
		offsetZ
	);
	//蝶型の敵の出現予定を読み込む
	m_pEnemySpawner->LoadEnemy(
		m_pStageConfig->GetCSVFolderName(),
		L"ButterflyEnemy", EnemyFactory::EnemyType::ButterflyEnemy,
		offsetZ
	);

	//岩の生成&初期化
	m_pRocks = RockDataSetter::CreateRock(m_pCamera, offsetZ, m_pStageConfig->GetCSVFolderName());
	//それぞれの岩の初期化
	for (std::shared_ptr<Rock> pRock : m_pRocks)
	{
		pRock->Init();
		//当たり判定のマネージャーに登録する
		m_pCollisionManager->RegisterRock(pRock);
	}

	//ビルの生成&初期化
	m_pBuildings = BuildingDataSetter::CreateBuilding(
		m_pCamera, offsetZ,
		m_pStageConfig->GetCSVFolderName(),
		m_pStageConfig->GetBuildingLoopStartZ(),
		m_pStageConfig->GetOneLapDistance()
	);

	//それぞれのビルの初期化
	for (std::shared_ptr<Building> pBuilding : m_pBuildings)
	{
		pBuilding->Init();
		//当たり判定のマネージャーに登録する
		m_pCollisionManager->RegisterBuilding(pBuilding);
	}
}

void GameScene::StartStage()
{
	//今のプレイヤーの位置を敵や岩が出てくる位置のオフセットにする
	m_stageOffsetZ = m_pPlayer->GetPos().z;

	CreateStageObjects(m_stageOffsetZ);
	m_isAppearEnemy = true;
}

#ifdef _DEBUG
void GameScene::WarpPlayer(float stageZ)
{
	//チュートリアル中ならスキップして、ワープ前の位置から通常ステージを始める
	if (!IsFinishedTutorial())
	{
		m_pTutorialController->Skip();
	}
	if (!m_isAppearEnemy)
	{
		StartStage();
	}

	//敵や岩と同じく、ステージのオフセット分ずらした位置へ移動する
	Vector3 pos = m_pPlayer->GetPos();
	pos.z = m_stageOffsetZ + stageZ;
	m_pPlayer->SetPos(pos);
}

void GameScene::RegisterDebugItems()
{
	DebugUI& debugUI = DebugUI::GetInstance();

	//ステージ
	debugUI.AddButton(this, L"Stage", L"最初からやり直す", [this]()
		{
			m_controller.ChangeScene(std::make_shared<GameScene>(m_controller, m_pStageConfig->GetStageNo()), 0.0f);
		});
	if (m_pTutorialController)
	{
		debugUI.AddButton(this, L"Stage", L"チュートリアルをスキップ", [this]()
			{
				m_pTutorialController->Skip();
			});
	}
	debugUI.AddButton(this, L"Stage", L"敵を全員倒す(ボス以外)", [this]()
	{
		m_pTargetManager->DebugDefeatAllEnemies();
	});
	debugUI.AddSliderAction(this, L"Stage",
		L"ステージ上のZ座標", 0.0f, m_pStageConfig->GetBossAppearZ(), L"プレイヤーをその位置へ移動",
		[this](float stageZ) { WarpPlayer(stageZ); });
	debugUI.AddText(this, L"Stage", [this]()
		{
			//ステージ開始位置からの距離(ワープのスライダーと同じ物差し)
			return L"プレイヤーZ: " +
				std::to_wstring(static_cast<int>(m_pPlayer->GetPos().z - m_stageOffsetZ));
		});

	//プレイヤー
	debugUI.AddText(this, L"Player", [this]()
		{
			const Vector3 pos = m_pPlayer->GetPos();
			return L"座標: (" + std::to_wstring(static_cast<int>(pos.x)) +
				L", " + std::to_wstring(static_cast<int>(pos.y)) +
				L", " + std::to_wstring(static_cast<int>(pos.z)) + L")";
		});
	debugUI.AddText(this, L"Player", [this]()
		{
			//画面の縦の中心(540)からの差で、上下の偏りを確認する(上が+、下が-)
			const Vector3 playerPos = m_pPlayer->GetPos();
			const Vector3 reticlePos = m_pTargetManager->GetReticlePos();
			const VECTOR playerScreen = ConvWorldPosToScreenPos(
				VGet(playerPos.x, playerPos.y, playerPos.z));
			const VECTOR reticleScreen = ConvWorldPosToScreenPos(
				VGet(reticlePos.x, reticlePos.y, reticlePos.z));
			return L"画面Y(中心からの差 上が+) 機体: " +
				std::to_wstring(static_cast<int>(540.0f - playerScreen.y)) +
				L" / レティクル: " +
				std::to_wstring(static_cast<int>(540.0f - reticleScreen.y));
		});
	debugUI.AddText(this, L"Player", [this]()
		{
			return L"HP: " + std::to_wstring(m_pPlayer->GetHealth()) +
				L" / " + std::to_wstring(m_pPlayer->GetMaxHealth());
		});
	debugUI.AddText(this, L"Player", [this]()
		{
			return L"ゲージ: " + std::to_wstring(static_cast<int>(m_pPlayer->GetSpecialGauge())) +
				L" / " + std::to_wstring(static_cast<int>(m_pPlayer->GetMaxSpecialGauge()));
		});
	debugUI.AddText(this, L"Player", [this]()
		{
			return std::wstring(L"被弾後の無敵: ") + (m_pPlayer->IsInvincible() ? L"中" : L"なし");
		});
	debugUI.AddButton(this, L"Player", L"HPを全回復", [this]()
		{
			m_pPlayer->DebugSetHealth(m_pPlayer->GetMaxHealth());
		});
	debugUI.AddSliderAction(this, L"Player",
		L"HP", 0.0f, static_cast<float>(m_pPlayer->GetMaxHealth()), L"HPを設定",
		[this](float health) { m_pPlayer->DebugSetHealth(static_cast<int>(health)); });

	//ボス
	debugUI.AddText(this, L"Boss", [this]()
	{
		if (m_pBoss)
		{
			return L"HP: " + std::to_wstring(m_pBoss->GetHealth()) +
				L" / " + std::to_wstring(m_pBoss->GetMaxHealth());
		}
		return std::wstring(L"ボスなし");
	});
	debugUI.AddText(this, L"Boss", [this]()
	{
		if (m_pBoss)
		{
			const Vector3 pos = m_pBoss->GetPos();
			return L"座標: (" + std::to_wstring(static_cast<int>(pos.x)) +
				L", " + std::to_wstring(static_cast<int>(pos.y)) +
				L", " + std::to_wstring(static_cast<int>(pos.z)) + L")";
		}
		return std::wstring(L"ボスなし");
	});
	debugUI.AddButton(this, L"Boss", L"ボスのHPを1にする", [this]()
	{
		if (!m_pBoss) return;
		m_pBoss->DebugSetHealth(1);
	});
	debugUI.AddButton(this, L"Boss", L"ボスを倒す", [this]()
	{
		if (!m_pBoss) return;
		//通常のダメージ処理を通すので、死亡演出なども本番と同じ流れになる
		m_pBoss->TakeDamage(m_pBoss->GetMaxHealth());
	});
}
#endif

void GameScene::Update()
{
	//インゲーム中の世界の更新
	UpdateGameWorld();

	//タイムスケールの更新
	Application::GetInstance().UpdateTimeScale();

	//フレームカウンターの更新
	m_frame++;

	//チュートリアルが終わっていれば通常ステージの敵や岩を生成する
	if (IsFinishedTutorial() &&
		!m_isAppearEnemy)
	{
		StartStage();
	}

	//UIマネージャーの更新
	m_pUIManager->Update();

	//サウンドマネージャーの更新
	m_pSoundManager->Update();

	//水滴エフェクトを更新
	//水しぶき中なら多く、雨のステージなら普通ぐらいの水滴を出す
	bool isSplashing = m_pPlayer->IsSplashing();
	bool isRainStage = m_pStageConfig->IsRainStage();
	if (isSplashing)
	{
		m_pWaterDropEffect->Update(WaterDropEffectAmount::Many);
	}
	else if (isRainStage)
	{
		m_pWaterDropEffect->Update(WaterDropEffectAmount::Medium);
	}
	else
	{
		//どちらでもなければ水滴を出さない
		m_pWaterDropEffect->Update(WaterDropEffectAmount::None);
	}

	//プレイヤーが特定のz座標まで到達したら
	//カメラを揺らしてボスを登場させる
	if (m_pPlayer->GetPos().z > m_pStageConfig->GetBossAppearZ() + m_stageOffsetZ &&
		m_isAppearEnemy)
	{
		//ボスが出現していない場合のみ行う
		if (!m_isAppearBoss)
		{
			//プレイヤーが何も行わないようにする
			// m_pPlayer->ChangeAllStateToDisabled();

			switch (m_bossApearState)
			{
			case BossApearState::None:
				//スタート時ステートに遷移
				m_pSoundManager->Stop(SoundManager::SoundType::GameBGM);
				m_bossApearState = BossApearState::Start;
				break;
			case BossApearState::Start:
				//カメラを揺らす(地震のように)
				m_pCamera->OnShake(boss_appear_shake_power, boss_appear_shake_frame);
				//ステージ2の場合はボスのカメラに切り替える
				if (m_pStageConfig->GetStageNo() == 1)
				{
					m_pCamera->ChangeBossAppearCamera();
				}
				//地震音を鳴らす
				m_pSoundManager->Play(SoundManager::SoundType::BossQuake);
				//揺れている間WARNINGを出す
				m_pWarningUI->Start(boss_appear_shake_frame);
				//WARNINGの音を鳴らす
				m_pSoundManager->Play(SoundManager::SoundType::Warning);
				//WARNINGステートに遷移
				m_bossApearState = BossApearState::Warning;
				break;

			case BossApearState::Warning:
				//揺れとWARNINGが終わったらムービーを再生する
				if (!m_pCamera->IsShake() && !m_pWarningUI->IsPlaying())
				{
					int movieH = ResourceLoader::GetInstance().GetGraphic(
						m_pStageConfig->GetBossAppearMovieID());
					//リトライで2回目以降に再生することもあるので、頭に戻してから再生する
					SeekMovieToGraph(movieH, 0);
					PlayMovieToGraph(movieH);
					m_isDrawBossMovie = true;
					//WARNINGの音はWARNINGより長いので、ムービーに重ならないようにフェードアウトする
					m_pSoundManager->FadeOut(SoundManager::SoundType::Warning, warning_se_fade_out_time);
					//ムービーが始まったらすぐボスBGMを流す
					m_pSoundManager->Play(SoundManager::SoundType::BossBGM, true);
					//ムービーステートに遷移
					m_bossApearState = BossApearState::Movie;
				}
				break;

			case BossApearState::Movie:
			{
				//プレイヤーの動きを止める
				m_pPlayer->ChangeAllStateToDisabled();

				//ムービーの再生が終わったら
				int movieH = ResourceLoader::GetInstance().GetGraphic(
					m_pStageConfig->GetBossAppearMovieID());
				if (GetMovieStateToGraph(movieH) == 0)
				{
					//ボスを作成
					CreateBoss();
					//地震音が鳴っていればフェードアウトする
					m_pSoundManager->FadeOut(SoundManager::SoundType::BossQuake, boss_quake_fade_out_time);
					//ステートをカメラズームに遷移
					m_bossApearState = BossApearState::CameraZoom;
				}
			}
			break;

			case BossApearState::CameraZoom:
				//カメラが揺れていないのを確認してから
				//カメラをムービーの最後と同じ位置へ移す
				//(ズームが終わるとプレイヤー追従に戻るので、そのままプレイヤーの位置へ引いて戻る)
				if (!m_pCamera->IsShake())
				{
					m_pCamera->OnZoomUp(
						boss_appear_zoom_speed,
						m_pBoss,
						m_pStageConfig->GetBossAppearCameraDist(),
						m_pStageConfig->GetBossAppearCameraHeight());
					//ボス出現フラグを立てる
					m_isAppearBoss = true;
					//ボスの行動を許可する
					m_pBoss->SetIsBossAppear(true);
					//プレイヤーも普通のステートに戻す
					m_pPlayer->ChangeAllStateToNormal();
				}
				break;
			}
		}

		//カメラがムービーの最後の位置へ移り終わったら、ムービーの描画をやめる
		if (m_isDrawBossMovie && m_isAppearBoss && !m_pCamera->IsZoom())
		{
			m_isDrawBossMovie = false;
		}

		//ボスが死亡待機状態になった瞬間、一度だけBGMをフェードアウトする
		if (IsBossDying() && !m_isBossDeathBGMFadeOut)
		{
			m_pSoundManager->FadeOut(SoundManager::SoundType::BossBGM, boss_death_bgm_fade_out_time);
			m_isBossDeathBGMFadeOut = true;
		}
	}

	//ボスを倒したらクリアにする
	if (m_pBoss != nullptr && m_pBoss->IsDead())
	{
		//リザルトに渡す情報を組み立てる
		ClearScene::ClearResultData resultData;
		resultData.clearTime = m_frame;
		resultData.defeatedEnemyCount = m_pPlayer->GetDefeatedEnemyCount();
		resultData.hitCount = m_pPlayer->GetHitCount();
		resultData.stageNo = m_pStageConfig->GetStageNo();

		m_controller.ChangeScene(
			std::make_shared<ClearScene>(
				m_controller, resultData),
			frame_per_second);
	}

	//ボスが死亡待機状態になったら
	if (IsBossDying())
	{
		//プレイヤーの進行を止める
		m_pPlayer->ChangeAllStateToDisabled();

		//カメラをズームする
		//ステージ1と2ではズームの限界距離が違うので分ける
		if (m_pStageConfig->GetStageNo() == 0)
		{
			m_pCamera->OnZoomUp(
				boss_zoom_speed,
				m_pBoss,
				boss_death_zoom_limit_stage1,
				boss_target_offset_y
			);
		}
		else
		{
			m_pCamera->OnZoomUp(
				boss_zoom_speed,
				m_pBoss,
				boss_death_zoom_limit_stage2,
				boss_death_target_offset_y_stage2
			);
		}
	}

	//プレイヤーが死亡したらゲームオーバーにする
	if (m_pPlayer->IsDead())
	{
		m_controller.ChangeScene(std::make_shared<GameoverScene>(m_controller, m_pStageConfig->GetStageNo()), frame_per_second);
	}

	//pauseをsceneに上乗せする
	//ムービーはポーズ中も再生が進んでしまうので、ムービー中はポーズさせない
	if (InputManager::GetInstance().IsTriggered(InputEvent::pause) &&
		m_bossApearState != BossApearState::Movie)
	{
		//ポーズを開くときも決定音を鳴らす
		m_pSoundManager->Play(SoundManager::SoundType::Decision);
		m_controller.PushScene(std::make_shared<PauseScene>(m_controller, m_pSoundManager));
	}
	if (m_pTutorialController)
	{
		//チュートリアルコントローラーの更新
		m_pTutorialController->Update();
	}
}

void GameScene::UpdateGameWorld()
{
	//全GameObjectのUpdateを呼ぶ
	GameObjectManager::GetInstance().UpdateAll();

	//プレイヤーが出現位置まで来たら敵を出す
	m_pEnemySpawner->Update();

	//雨のエフェクトの更新
	if (m_rainEffectHandle >= 0)
	{
		//エフェクトの位置の調整する
		m_pEffectManager->SetPos(m_rainEffectHandle, m_pCamera->GetPos());
	}

	//エフェクトマネージャーの更新
	m_pEffectManager->Update();

	//衝突判定マネージャーの更新
	m_pCollisionManager->Update();

	//バレットマネージャーの更新
	m_pBulletManager->Update();

	//タッゲットマネージャーの更新
	m_pTargetManager->Update();

	//水マネージャーの更新
	if (m_pWaterManager)
	{
		m_pWaterManager->Update();
	}
}

void GameScene::CreateBoss()
{
	//ボスエネミーの初期化
	if (m_pStageConfig->GetBossType() == StageConfig::BossType::Spider)
	{
		m_pBoss = SpiderBossDataSetter::CreateEnemy(
		m_context,
		m_pStageConfig->GetCSVFolderName());
	}
	else
	{
		m_pBoss = GunshipBossDataSetter::CreateEnemy(
		m_context,
		m_pStageConfig->GetCSVFolderName());
	}
	m_pBoss->Init();
	//2ステージ目のボスだけターゲットマネージャーに登録する(放熱中の弱点をロックオンするため。1ステージ目のボスはロックオンしない)
	if (m_pStageConfig->GetBossType() != StageConfig::BossType::Spider)
	{
		m_pTargetManager->Register(m_pBoss);
	}

	//SpiderBossであればボスに工場をセットする
	std::shared_ptr<SpiderBoss> pSpider = std::dynamic_pointer_cast<SpiderBoss>(m_pBoss);
	if (pSpider) pSpider->SetEnemyFactory(m_pEnemyFactory);

	//ボスの位置を改めてセットする
	Vector3 bossPos = m_pBoss->GetPos();
	//CSVのZはプレイヤーが出現位置にいるときのボスまでの距離として読む
	float bossDist = bossPos.z - m_pStageConfig->GetBossAppearZ();
	//プレイヤーの今の位置から、その距離だけ先に出す
	bossPos.z = m_pPlayer->GetPos().z + bossDist;
	m_pBoss->SetPos(bossPos);

	//HPゲージのUIをUIマネージャーに登録
	m_pUIManager->Register(std::make_shared<BossHPGaugeUI>(m_pBoss));

	//当たり判定マネージャーにボスを登録
	m_pCollisionManager->RegisterBoss(m_pBoss);
}

bool GameScene::IsBossDying()
{
	//存在していて死んでいる場合はtrueを返す
	return m_pBoss != nullptr && m_pBoss->IsDying();
}

void GameScene::Draw()
{
	//WaterRevealManagerのインスタンスを取得
	WaterRevealManager& revealManager = WaterRevealManager::GetInstance();
	//水ありの場合のみ物体が水によって透けるようにする
	if (m_pStageConfig->HasSea())
	{
		//キャプチャ開始
		revealManager.BeginCapture();
		//視野角とNearFarを再設定
		m_pCamera->SetUpCamera();
		//キャプチャのほうに全オブジェクトの描画を行う
		//これはキャプチャの方に描画しただけなので、のちにまたすべてを描画する必要がある
		GameObjectManager::GetInstance().DrawAll();

		//キャプチャを終了
		revealManager.EndCapture();
	}

	//描画先をブーストエフェクト用のオフスクリーンに切り替え
	m_pBoostingEffect->ChangeBoostEffectRT();

	//視野角とNearFarを再設定
	m_pCamera->SetUpCamera();

	//スカイボックスの描画
	m_pSkyBox->Draw(m_pCamera->GetPos());

	//グリッドの描画
	DrawGrid();

	//全GameObjectのDrawを呼ぶ
	GameObjectManager::GetInstance().DrawAll();

	//水マネージャーの描画
	if (m_pWaterManager)
	{
		m_pWaterManager->Draw();
	}

	//レティクルよりプレイヤーが優先的に描画されてほしいので
	//プレイヤーをもう一度描画する
	m_pPlayer->Draw();

	//エフェクトの描画
	m_pEffectManager->Draw();

	if (!IsBossDying())
	{
		//水滴用のオフスクリーンにブーストエフェクト込みの世界を描画する
		m_pWaterDropEffect->ChangeWaterDropEffectRT();
	}
	else
	{
		//死んでいる場合はバックバッファに戻してから画面描画
		m_pBoostingEffect->ChangeNormalRT();

	}

	//ブースト中であればブーストエフェクトを描画
	m_pBoostingEffect->Draw(m_pPlayer->IsBoosting());

	//ボスが死んでいるときは描画しない
	if (!IsBossDying())
	{
		//バックバッファに戻す
		m_pWaterDropEffect->ChangeNormalRT();

		//水滴シェーダーを通した世界とブーストエフェクトを描画
		m_pWaterDropEffect->Draw();
		//カメラを再設定
		m_pCamera->SetUpCamera();
		//全てのUIを描画する
		m_pUIManager->Draw();
	}

	//ボス登場ムービーの再生中は、画面全体にムービーを描画する
	if (m_isDrawBossMovie)
	{
		const Size& wsize = Application::GetInstance().GetWindowSize();
		DrawExtendGraph(0, 0, wsize.width, wsize.height,
			ResourceLoader::GetInstance().GetGraphic(m_pStageConfig->GetBossAppearMovieID()),
			FALSE);
	}
}

void GameScene::DrawGrid()
{
#ifdef _DEBUG
	if (!DebugManager::GetInstance().IsDebugDrawEnabled()) return;

	//直線の始点と終点
	VECTOR startPos;
	VECTOR endPos;

	//ステージのサイズに合わせてグリッドを描画する
	for (int z = static_cast<int>(-grid_size.z);
		z <= static_cast<int>(grid_size.z); z += 100)
	{
		startPos = VGet(-grid_size.x, 0.0f, static_cast<float>(z));
		endPos = VGet(grid_size.x, 0.0f, static_cast<float>(z));
		DrawLine3D(startPos, endPos, 0xff0000);
	}
	for (int x = static_cast<int>(-grid_size.x); x <= static_cast<int>(grid_size.x); x += 100)
	{
		startPos = VGet(static_cast<float>(x), 0.0f, -grid_size.z);
		endPos = VGet(static_cast<float>(x), 0.0f, grid_size.z);
		DrawLine3D(startPos, endPos, 0x0000ff);
	}
#endif
}

SceneID GameScene::GetSceneID() const
{
	return SceneID::Game;
}

bool GameScene::IsFinishedTutorial() const
{
	return !m_pTutorialController || m_pTutorialController->IsFinished();
}
