#define NOMINMAX
#include <DxLib.h>
#include <algorithm>

#include "PauseScene.h"
#include "SceneID.h"
#include "SceneController.h"
#include "Manager/InputManager.h"
#include "Main/Application.h"
#include "Constants/ShaderRegister.h"
#include "Manager/ResourceLoader.h"
#include "Scene/TitleScene.h"
#include "Utility/GraphShaderDraw.h"
#include "Manager/SoundManager.h"
#include "Manager/SettingManager.h"

namespace
{
	//スキャンラインを入れる周期
	constexpr float scanline_frequency = 280.0f;
	//選択肢の背景画像
	constexpr float back_ground_ratio_x = 0.5f;//画面に対して横位置をどのあたりにしたいか
	constexpr float back_ground_ratio_y = 0.5f;//画面に対して縦位置をどのあたりにしたいか
	constexpr double back_ground_graph_scale = 1.8;//背景画像のサイズ
	//背景の開く時間
	constexpr int background_opne_max_frame = 15;
	//サイズ
	//(選択肢3つが背景の内側の黒い部分(画面の高さの約0.34〜0.70)に収まる大きさ)
	constexpr double select_graph_scale = 0.8;
	//ゲームに戻るの選択肢の場所
	const Vector2 back_game_ratio = Vector2(0.5f, 0.40f);
	//タイトルに戻るの選択肢の場所
	const Vector2 back_title_ratio = Vector2(0.5f, 0.52f);
	//設定の選択肢の場所
	const Vector2 option_ratio = Vector2(0.5f, 0.64f);

	//シェーダに渡すときに、早すぎるため倍率を低くする
	constexpr float time_speed = 0.1f;
	//ポーズ中の黒画像のアルファ
	constexpr int black_graph_alpha = 126;
}

PauseScene::PauseScene(
	SceneController& controller,
	std::weak_ptr<SoundManager> pSoundManager) :
	Scene(controller),
	m_pSoundManager(pSoundManager)
{
}

PauseScene::~PauseScene()
{
}

void PauseScene::Init()
{
	//グリッチシェーダのロード
	m_glitchPSH = LoadPixelShader(L"GlitchPS.pso");

	//シェーダバッファを作成
	m_cbufferGlitch = CreateShaderConstantBuffer(sizeof(GlitchBuffer));
	m_pCBuffGlitchData = static_cast<GlitchBuffer*>(GetBufferShaderConstantBuffer(m_cbufferGlitch));
	//スキャンラインを入れる周期をシェーダに渡す
	m_pCBuffGlitchData->scanlineFrequency = scanline_frequency;
	UpdateShaderConstantBuffer(m_cbufferGlitch);
}

void PauseScene::Update()
{
	//フレーム更新
	m_frame++;
	m_pCBuffGlitchData->time = m_frame * time_speed;
	UpdateShaderConstantBuffer(m_cbufferGlitch);

	InputManager& input = InputManager::GetInstance();

	//借りているサウンドマネージャー(GameScene所有)。ポーズ中はGameScene::Updateが止まるので
	//フェード等は進まないが、単発SEの再生には問題ない
	auto pSound = m_pSoundManager.lock();

	//選択肢のカーソルもこのフェーズ以外では触れないようにする
	//下入力で選択肢を下に移動(indexを増やす)
	if (input.IsTriggered(InputEvent::down))
	{
		//カーソルが乗った時の音を鳴らす
		if (pSound) pSound->Play(SoundManager::SoundType::OnCursor);

		//選択肢の最大数で割った余りを取ることで、
		//選択肢の範囲内に収める
		m_select =
			static_cast<Select>(
				(static_cast<int>(m_select) + 1) %
				static_cast<int>(Select::Max
					));
	}
	//上入力で選択肢を上に移動(indexを減らす)
	if (input.IsTriggered(InputEvent::up))
	{
		//カーソルが乗った時の音を鳴らす
		if (pSound) pSound->Play(SoundManager::SoundType::OnCursor);

		//選択肢の最大数で割った余りを取ることで、
		//選択肢の範囲内に収める
		m_select =
			static_cast<Select>(
				(static_cast<int>(m_select) - 1 + static_cast<int>(Select::Max)) %
				static_cast<int>(Select::Max)
				);
	}

	//選択肢背景の開く演出用のフレーム更新
	m_backGroundOpenFrame++;
	if (m_backGroundOpenFrame > background_opne_max_frame)
	{
		m_backGroundOpenFrame = background_opne_max_frame;
	}

	//背景が開ききっているときだけ決定入力を受け付ける
	if (m_backGroundOpenFrame >= background_opne_max_frame &&
		input.IsTriggered(InputEvent::ok))
	{
		//決定音を鳴らす
		if (pSound) pSound->Play(SoundManager::SoundType::Decision);

		switch (m_select)
		{
		case Select::BackGame:
		{
			//ゲームに戻る(ポーズシーンを閉じるだけ)
			m_controller.PopScene();
			break;
		}
		case Select::BackTitle:
		{
			//タイトルシーンに遷移する
			m_controller.ChangeScene(
				std::make_shared<TitleScene>(
					m_controller), 60.0f);
			break;
		}
		case Select::Option:
		{
			//チャージショットの撃ち方を切り替える(ポーズは閉じない)
			SettingManager::GetInstance().ToggleChargeShootType();
			break;
		}
		}

	}
	if (m_backGroundOpenFrame >= background_opne_max_frame)
	{
		//Bボタンでも閉じるようにする
		if (input.IsTriggered(InputEvent::close))
		{
			//決定音を鳴らす
			if (pSound) pSound->Play(SoundManager::SoundType::Decision);
			//ゲームに戻る(ポーズシーンを閉じるだけ)
			m_controller.PopScene();
		}
	}
	//現在の選択肢と前のフレームの選択肢を比較して
	//変わっていたらワイプの進行度をリセット
	if (m_select != m_prevSelectIdx)
	{
		m_wipeProgress[static_cast<int>(m_select)] = 0.0f;
	}
	//選択肢が一致しているワイプ進行度を増やす
	//一致しないもののワイプ進行度を減らす
	for (int i = 0; i < static_cast<int>(Select::Max); i++)
	{
		Select current = static_cast<Select>(i);
		if (current == m_select)
		{
			m_wipeProgress[i] += 1.0f / 15.0f;
		}
		else
		{
			m_wipeProgress[i] -= 1.0f / 15.0f;
		}
		m_wipeProgress[i] = std::clamp(m_wipeProgress[i], 0.0f, 1.0f);
	}

	//前フレームの選択肢を保存
	m_prevSelectIdx = m_select;
}

void PauseScene::Draw()
{
	const auto& wsize = Application::GetInstance().GetWindowSize();
	//UIの見た目の大きさをDebug/Releaseで揃えるためのスケール
	float uiScale = Application::GetInstance().GetUIScale();

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, black_graph_alpha);
	DrawBox(0, 0, wsize.width, wsize.height, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	ResourceLoader& loader = ResourceLoader::GetInstance();

	SetUsePixelShader(m_glitchPSH);
	SetShaderConstantBuffer(m_cbufferGlitch, DX_SHADERTYPE_PIXEL, ShaderRegister::glitch_buffer);

	//画像をカーテンのように開く感じで表示するために
	//進行度計算
	float openProgress = static_cast<float>(m_backGroundOpenFrame) /
		static_cast<float>(background_opne_max_frame);

	//中心を基準に左右対称の範囲を計算
	float uvMinU = 0.5f - openProgress * 0.5f;
	float uvMaxU = 0.5f + openProgress * 0.5f;

	//選択肢背景画像
	int backgroundH = loader.GetGraphic(ResourceLoader::GraphicID::SelectBackGround);
	DrawGraphToShaderByCenter(
		wsize.width * back_ground_ratio_x, wsize.height * back_ground_ratio_y,
		back_ground_graph_scale * uiScale, backgroundH,
		1.0f,
		uvMaxU,
		uvMinU
	);

	//設定の選択肢は、今のチャージショットの撃ち方に合わせた画像にする
	ResourceLoader::GraphicID optionID = ResourceLoader::GraphicID::OptionRelease;
	ResourceLoader::GraphicID optionOnCursorID = ResourceLoader::GraphicID::OptionReleaseOnCursor;
	if (SettingManager::GetInstance().GetChargeShootType() == SettingManager::ChargeShootType::PressAgain)
	{
		optionID = ResourceLoader::GraphicID::OptionPressAgain;
		optionOnCursorID = ResourceLoader::GraphicID::OptionPressAgainOnCursor;
	}

	//選択肢ごとの場所と画像(Selectの順番に並べる)
	struct SelectGraph
	{
		Vector2 posRatio;//画面に対する位置の割合
		int handle;//普段の画像
		int onCursorHandle;//カーソルが乗っているときの画像
	};
	const std::array<SelectGraph, static_cast<size_t>(Select::Max)> selectGraphs =
	{
		{
			{ back_game_ratio,
				loader.GetGraphic(ResourceLoader::GraphicID::BackGame),
				loader.GetGraphic(ResourceLoader::GraphicID::BackGameOnCursor) },
			{ back_title_ratio,
				loader.GetGraphic(ResourceLoader::GraphicID::BackTitle),
				loader.GetGraphic(ResourceLoader::GraphicID::BackTitleOnCursor) },
			{ option_ratio,
				loader.GetGraphic(optionID),
				loader.GetGraphic(optionOnCursorID) },
		}
	};

	//選択肢の描画
	for (int i = 0; i < static_cast<int>(Select::Max); i++)
	{
		const SelectGraph& graph = selectGraphs[i];
		float centerX = wsize.width * graph.posRatio.x;
		float centerY = wsize.height * graph.posRatio.y;

		//背景が開いている途中は、背景と同じようにカーテンのように開く
		if (openProgress != 1.0f)
		{
			DrawGraphToShaderByCenter(
				centerX, centerY,
				select_graph_scale * uiScale, graph.handle,
				1.0f,
				uvMaxU,
				uvMinU
			);
		}
		//カーソルが乗っている選択肢は、カーソルが乗っているときの画像をワイプで出す
		else if (static_cast<Select>(i) == m_select)
		{
			if (m_wipeProgress[i] > 0.0f)
			{
				DrawGraphToShaderByCenter(
					centerX, centerY,
					select_graph_scale * uiScale, graph.onCursorHandle,
					1.0f,
					m_wipeProgress[i]
				);
			}
		}
		else
		{
			DrawGraphToShaderByCenter(
				centerX, centerY,
				select_graph_scale * uiScale, graph.handle,
				1.0f
			);
		}
	}

	SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, ShaderRegister::glitch_buffer);
	SetUsePixelShader(-1);
}

SceneID PauseScene::GetSceneID() const
{
	return SceneID::Pause;
}
