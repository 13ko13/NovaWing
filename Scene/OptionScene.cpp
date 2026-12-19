#define NOMINMAX
#include <DxLib.h>
#include <algorithm>

#include "OptionScene.h"
#include "SceneID.h"
#include "SceneController.h"
#include "Manager/InputManager.h"
#include "Main/Application.h"
#include "Constants/ShaderRegister.h"
#include "Manager/ResourceLoader.h"
#include "Utility/GraphShaderDraw.h"
#include "Manager/SoundManager.h"
#include "Manager/SettingManager.h"

namespace
{
	//スキャンラインを入れる周期(ポーズと同じ)
	constexpr float scanline_frequency = 280.0f;
	//シェーダに渡すときに、早すぎるため倍率を低くする(ポーズと同じ)
	constexpr float time_speed = 0.1f;

	//選択肢の背景画像(ポーズの背景と同じ場所・大きさにして、ポーズの選択肢を隠す)
	constexpr float back_ground_ratio_x = 0.5f;//画面に対して横位置をどのあたりにしたいか
	constexpr float back_ground_ratio_y = 0.5f;//画面に対して縦位置をどのあたりにしたいか
	constexpr double back_ground_graph_scale = 1.8;//背景画像のサイズ

	//選択肢が開く時間
	constexpr int select_open_max_frame = 15;
	//カーソルが乗った選択肢のワイプにかかるフレーム
	constexpr float wipe_frame = 15.0f;

	//選択肢の大きさ
	//(選択肢4つが背景の内側の黒い部分(画面の高さの約0.34〜0.70)に収まる大きさ)
	constexpr double select_graph_scale = 0.65;
	//選択肢の横の位置(画面に対する割合)
	constexpr float select_ratio_x = 0.5f;
	//一番上の選択肢の縦の位置(画面に対する割合)
	constexpr float first_select_ratio_y = 0.3925f;
	//選択肢の縦の間隔(画面に対する割合)
	constexpr float select_spacing_ratio_y = 0.085f;

	//音量のスライダー(選択肢の画像(768x512)の中の座標で決めている)
	//画像の中心
	constexpr float select_graph_center_x = 384.0f;
	constexpr float select_graph_center_y = 256.0f;
	//一番左の目盛りの左端
	constexpr float slider_left = 310.0f;
	//目盛り1つの幅と、目盛りの間の隙間
	constexpr float slider_block_width = 22.0f;
	constexpr float slider_block_gap = 6.0f;
	//目盛りの下端と、一番右の(一番高い)目盛りの高さ
	constexpr float slider_bottom = 278.0f;
	constexpr float slider_max_block_height = 44.0f;
	//一番左の(一番低い)目盛りの高さの割合(右に行くほど高くして、音量だと分かる形にする)
	constexpr float slider_min_block_height_rate = 0.35f;
	//空の目盛りの枠の太さ
	constexpr float slider_empty_block_thickness = 2.0f;
	//左右の矢印(カーソルが乗っているときだけ出して、左右で変えられることを見せる)
	constexpr float slider_arrow_width = 16.0f;//矢印の幅
	constexpr float slider_arrow_half_height = 16.0f;//矢印の高さの半分
	constexpr float slider_arrow_space = 12.0f;//矢印と目盛りの間

	//UIのミント色(選択肢の画像と同じ色)
	constexpr unsigned int mint_color = 0x60E9A4;
	//カーソルが乗っているとき(枠が塗りつぶされているとき)の色
	constexpr unsigned int on_cursor_color = 0x000000;
}

OptionScene::OptionScene(
	SceneController& controller,
	std::weak_ptr<SoundManager> pSoundManager) :
	Scene(controller),
	m_pSoundManager(pSoundManager)
{
}

OptionScene::~OptionScene()
{
	//オプションを開くたびにInitで読み込んでいるので、閉じるときに消す
	DeleteShader(m_glitchPSH);
	DeleteShaderConstantBuffer(m_cbufferGlitch);
}

void OptionScene::Init()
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

void OptionScene::Update()
{
	//フレーム更新
	m_frame++;
	m_pCBuffGlitchData->time = m_frame * time_speed;
	UpdateShaderConstantBuffer(m_cbufferGlitch);

	//選択肢が開く演出用のフレーム更新
	m_selectOpenFrame = std::min(m_selectOpenFrame + 1, select_open_max_frame);

	InputManager& input = InputManager::GetInstance();
	auto pSound = m_pSoundManager.lock();

	//選択肢が開ききるまでは入力を受け付けない
	if (m_selectOpenFrame < select_open_max_frame) return;

	//上下で選択肢を移動(選択肢の最大数で割った余りを取って、範囲内に収める)
	const int selectNum = static_cast<int>(Select::Max);
	if (input.IsTriggered(InputEvent::down))
	{
		if (pSound) pSound->Play(SoundManager::SoundType::OnCursor);
		m_select = static_cast<Select>((static_cast<int>(m_select) + 1) % selectNum);
	}
	if (input.IsTriggered(InputEvent::up))
	{
		if (pSound) pSound->Play(SoundManager::SoundType::OnCursor);
		m_select = static_cast<Select>((static_cast<int>(m_select) - 1 + selectNum) % selectNum);
	}

	//左右で設定を変える
	if (input.IsTriggered(InputEvent::left))
	{
		ChangeSetting(-1);
	}
	if (input.IsTriggered(InputEvent::right))
	{
		ChangeSetting(+1);
	}

	//決定
	if (input.IsTriggered(InputEvent::ok))
	{
		switch (m_select)
		{
		case Select::ChargeShootType:
			//チャージの撃ち方は2つしかないので、決定でも切り替えられるようにする
			if (pSound) pSound->Play(SoundManager::SoundType::Decision);
			SettingManager::GetInstance().ToggleChargeShootType();
			break;
		case Select::BackPause:
			//ポーズに戻る(PopSceneでこのシーンは消えるので、すぐに抜ける)
			if (pSound) pSound->Play(SoundManager::SoundType::Decision);
			m_controller.PopScene();
			return;
		default:
			//音量は左右で変えるので、決定では何もしない
			break;
		}
	}

	//Bボタンでもポーズに戻る(PopSceneでこのシーンは消えるので、すぐに抜ける)
	if (input.IsTriggered(InputEvent::close))
	{
		if (pSound) pSound->Play(SoundManager::SoundType::Decision);
		m_controller.PopScene();
		return;
	}

	//選択肢が変わったら、新しく乗った選択肢のワイプを最初から
	if (m_select != m_prevSelect)
	{
		m_wipeProgress[static_cast<int>(m_select)] = 0.0f;
	}
	//カーソルが乗っている選択肢はワイプを進め、それ以外は戻す
	for (int i = 0; i < selectNum; i++)
	{
		if (static_cast<Select>(i) == m_select)
		{
			m_wipeProgress[i] += 1.0f / wipe_frame;
		}
		else
		{
			m_wipeProgress[i] -= 1.0f / wipe_frame;
		}
		m_wipeProgress[i] = std::clamp(m_wipeProgress[i], 0.0f, 1.0f);
	}
	m_prevSelect = m_select;
}

void OptionScene::ChangeSetting(int direction)
{
	SettingManager& setting = SettingManager::GetInstance();
	auto pSound = m_pSoundManager.lock();

	switch (m_select)
	{
	case Select::ChargeShootType:
		//2つしかないので、左右どちらでも切り替える
		setting.ToggleChargeShootType();
		if (pSound) pSound->Play(SoundManager::SoundType::Decision);
		break;
	case Select::SEVolume:
		setting.SetSEVolumeLevel(setting.GetSEVolumeLevel() + direction);
		//変えた後の効果音の音量で鳴らして、どのくらいの大きさか聞かせる
		if (pSound) pSound->ApplyVolumeSetting();
		if (pSound) pSound->Play(SoundManager::SoundType::OnCursor);
		break;
	case Select::BGMVolume:
		//鳴っているBGMの音量がすぐ変わるので、それで大きさが分かる
		setting.SetBGMVolumeLevel(setting.GetBGMVolumeLevel() + direction);
		if (pSound) pSound->ApplyVolumeSetting();
		if (pSound) pSound->Play(SoundManager::SoundType::OnCursor);
		break;
	default:
		//ポーズに戻るは左右では何もしない
		break;
	}
}

void OptionScene::Draw()
{
	const auto& wsize = Application::GetInstance().GetWindowSize();
	//UIの見た目の大きさをDebug/Releaseで揃えるためのスケール
	float uiScale = Application::GetInstance().GetUIScale();
	ResourceLoader& loader = ResourceLoader::GetInstance();
	const SettingManager& setting = SettingManager::GetInstance();

	SetUsePixelShader(m_glitchPSH);
	SetShaderConstantBuffer(m_cbufferGlitch, DX_SHADERTYPE_PIXEL, ShaderRegister::glitch_buffer);

	//背景は最初から全部出して、下にあるポーズの選択肢を隠す
	DrawGraphToShaderByCenter(
		wsize.width * back_ground_ratio_x, wsize.height * back_ground_ratio_y,
		back_ground_graph_scale * uiScale,
		loader.GetGraphic(ResourceLoader::GraphicID::SelectBackGround));

	//選択肢はカーテンのように中心から左右に開く
	float openProgress = static_cast<float>(m_selectOpenFrame) /
		static_cast<float>(select_open_max_frame);
	float uvMinU = 0.5f - openProgress * 0.5f;
	float uvMaxU = 0.5f + openProgress * 0.5f;

	//チャージの選択肢は、今の撃ち方に合わせた画像にする
	ResourceLoader::GraphicID chargeID = ResourceLoader::GraphicID::OptionRelease;
	ResourceLoader::GraphicID chargeOnCursorID = ResourceLoader::GraphicID::OptionReleaseOnCursor;
	if (setting.GetChargeShootType() == SettingManager::ChargeShootType::PressAgain)
	{
		chargeID = ResourceLoader::GraphicID::OptionPressAgain;
		chargeOnCursorID = ResourceLoader::GraphicID::OptionPressAgainOnCursor;
	}

	//選択肢ごとの画像(Selectの順番に並べる)
	struct SelectGraph
	{
		int handle;//普段の画像
		int onCursorHandle;//カーソルが乗っているときの画像
	};
	const std::array<SelectGraph, static_cast<size_t>(Select::Max)> selectGraphs =
	{
		{
			{ loader.GetGraphic(chargeID),
				loader.GetGraphic(chargeOnCursorID) },
			{ loader.GetGraphic(ResourceLoader::GraphicID::OptionSEVolume),
				loader.GetGraphic(ResourceLoader::GraphicID::OptionSEVolumeOnCursor) },
			{ loader.GetGraphic(ResourceLoader::GraphicID::OptionBGMVolume),
				loader.GetGraphic(ResourceLoader::GraphicID::OptionBGMVolumeOnCursor) },
			{ loader.GetGraphic(ResourceLoader::GraphicID::OptionBack),
				loader.GetGraphic(ResourceLoader::GraphicID::OptionBackOnCursor) },
		}
	};

	float selectScale = static_cast<float>(select_graph_scale) * uiScale;
	float centerX = wsize.width * select_ratio_x;

	//選択肢の描画
	for (int i = 0; i < static_cast<int>(Select::Max); i++)
	{
		const SelectGraph& graph = selectGraphs[i];
		float centerY = wsize.height * (first_select_ratio_y + select_spacing_ratio_y * i);

		//開いている途中は、カーテンのように開く
		if (openProgress < 1.0f)
		{
			DrawGraphToShaderByCenter(centerX, centerY, selectScale, graph.handle, 1.0f, uvMaxU, uvMinU);
		}
		//カーソルが乗っている選択肢は、カーソルが乗っているときの画像をワイプで出す
		else if (static_cast<Select>(i) == m_select)
		{
			if (m_wipeProgress[i] > 0.0f)
			{
				DrawGraphToShaderByCenter(centerX, centerY, selectScale, graph.onCursorHandle, 1.0f, m_wipeProgress[i]);
			}
		}
		else
		{
			DrawGraphToShaderByCenter(centerX, centerY, selectScale, graph.handle, 1.0f);
		}
	}

	SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, ShaderRegister::glitch_buffer);
	SetUsePixelShader(-1);

	//音量のスライダーは、選択肢が開ききってから出す
	if (openProgress < 1.0f) return;

	//音量の選択肢の縦の位置
	float seCenterY = wsize.height * (first_select_ratio_y + select_spacing_ratio_y * static_cast<int>(Select::SEVolume));
	float bgmCenterY = wsize.height * (first_select_ratio_y + select_spacing_ratio_y * static_cast<int>(Select::BGMVolume));

	DrawVolumeSlider(centerX, seCenterY, selectScale,
		setting.GetSEVolumeLevel(), m_select == Select::SEVolume,
		m_wipeProgress[static_cast<int>(Select::SEVolume)]);
	DrawVolumeSlider(centerX, bgmCenterY, selectScale,
		setting.GetBGMVolumeLevel(), m_select == Select::BGMVolume,
		m_wipeProgress[static_cast<int>(Select::BGMVolume)]);
}

void OptionScene::DrawVolumeSlider(
	float centerX, float centerY, float scale,
	int volumeLevel, bool isOnCursor, float cursorWipeProgress) const
{
	//選択肢の画像の中の座標を、画面の座標にする
	auto toScreenX = [&](float graphX) { return centerX + (graphX - select_graph_center_x) * scale; };
	auto toScreenY = [&](float graphY) { return centerY + (graphY - select_graph_center_y) * scale; };

	//画像の幅(ワイプの進み具合は画像の幅に対する割合なので、目盛りがワイプの内側かを調べるのに使う)
	constexpr float select_graph_width = select_graph_center_x * 2.0f;

	const int blockNum = SettingManager::max_volume_level;
	for (int i = 0; i < blockNum; i++)
	{
		float left = slider_left + (slider_block_width + slider_block_gap) * i;
		float right = left + slider_block_width;
		//右に行くほど高くする
		float heightRate = slider_min_block_height_rate +
			(1.0f - slider_min_block_height_rate) * i / (blockNum - 1);
		float top = slider_bottom - slider_max_block_height * heightRate;

		//カーソルが乗っている画像(塗りつぶされた枠)がこの目盛りまで来ていたら黒、まだならミント色
		float blockCenterU = (left + right) * 0.5f / select_graph_width;
		unsigned int color = mint_color;
		if (isOnCursor && blockCenterU < cursorWipeProgress)
		{
			color = on_cursor_color;
		}

		//今の音量までの目盛りは塗りつぶし、それより上は枠だけ
		bool isFilled = i < volumeLevel;
		DrawBoxAA(
			toScreenX(left), toScreenY(top),
			toScreenX(right), toScreenY(slider_bottom),
			color, isFilled, slider_empty_block_thickness * scale);
	}

	//カーソルが乗っていて、ワイプが終わっていたら左右の矢印を出す
	if (!isOnCursor || cursorWipeProgress < 1.0f) return;

	float arrowCenterY = slider_bottom - slider_max_block_height * 0.5f;
	//左の矢印(音量を下げられるときだけ)
	if (volumeLevel > 0)
	{
		float tipX = slider_left - slider_arrow_space - slider_arrow_width;
		float baseX = slider_left - slider_arrow_space;
		DrawTriangleAA(
			toScreenX(tipX), toScreenY(arrowCenterY),
			toScreenX(baseX), toScreenY(arrowCenterY - slider_arrow_half_height),
			toScreenX(baseX), toScreenY(arrowCenterY + slider_arrow_half_height),
			on_cursor_color, true);
	}
	//右の矢印(音量を上げられるときだけ)
	if (volumeLevel < blockNum)
	{
		float sliderRight = slider_left + (slider_block_width + slider_block_gap) * blockNum - slider_block_gap;
		float baseX = sliderRight + slider_arrow_space;
		float tipX = baseX + slider_arrow_width;
		DrawTriangleAA(
			toScreenX(tipX), toScreenY(arrowCenterY),
			toScreenX(baseX), toScreenY(arrowCenterY - slider_arrow_half_height),
			toScreenX(baseX), toScreenY(arrowCenterY + slider_arrow_half_height),
			on_cursor_color, true);
	}
}

SceneID OptionScene::GetSceneID() const
{
	return SceneID::Option;
}
