#define NOMINMAX
#include <DxLib.h>
#include <algorithm>
#include <cassert>

#include "TutorialMessageScene.h"
#include "Main/Application.h"
#include "Manager/ResourceLoader.h"
#include "Manager/InputManager.h"
#include "Manager/SoundManager.h"
#include "SceneController.h"
#include "Constants/ShaderRegister.h"
#include "Utility/GraphShaderDraw.h"

namespace
{
	//メッセージの箱の上端の位置
	constexpr float message_box_start_y_ratio = 0.1f;

	//箱の下側に空けておく「A」用の段の高さ(1920x1080基準)
	//文字の下にこの高さぶんの段を足して、文字と「A」が被らないようにする
	constexpr float next_prompt_area_height = 80.0f;
	//箱の最小の幅(1920x1080基準)
	//短い文でも「A」が箱からはみ出さないようにする
	constexpr float message_box_min_width = 300.0f;

	//メッセージを連打ですぐに閉じてしまうのを防止する
	//閉じられるようになるまでのフレーム
	constexpr int close_enable_frame = 60;

	//「A」の画像の拡大率(リザルト画面と同じ)
	constexpr double next_prompt_scale = 0.6;

	//メッセージと枠の間
	constexpr float message_text_margin = 20.0f;

	//枠線の色(Aボタン・「次へ」の画像と同じ緑)と太さ(右上のタスク枠(TutorialUI)と同じ)
	constexpr unsigned int message_frame_color = 0x60e9a4;
	constexpr int message_frame_thickness = 3;

	//一つの文字を出すまでのフレーム
	constexpr int char_appear_frame = 3;

	//スキャンラインを入れる周期
	constexpr float scanline_frequency = 280.0f;
	//シェーダにフレームを渡すときに値が大きすぎるので小さくするための値
	constexpr float time_speed = 0.1f;

	//外側の光彩のぼかしの範囲と強さ
	constexpr int glow_blur_range = 16;
	constexpr int glow_blur_strength = 1400;
	//外側の光彩の濃さ
	constexpr float glow_alpha = 1.0f;
}

TutorialMessageScene::TutorialMessageScene(
	SceneController& controller,
	const std::wstring& hintText,
	std::weak_ptr<SoundManager> pSoundManager) :
	Scene(controller),
	m_hintText(hintText),
	m_pSoundManager(pSoundManager)
{
}

TutorialMessageScene::~TutorialMessageScene()
{
	//オフスクリーンとシェーダとバッファを解放する
	DeleteGraph(m_screenH);
	DeleteGraph(m_glowH);
	DeleteShader(m_glitchPSH);
	DeleteShaderConstantBuffer(m_cbufferGlitch);
}

void TutorialMessageScene::Init()
{
	m_textFontHandle = ResourceLoader::GetInstance().GetFont(
		ResourceLoader::FontID::Message
	);

	//メッセージが出た音を鳴らす
	if (std::shared_ptr<SoundManager> pSoundManager = m_pSoundManager.lock())
	{
		pSoundManager->Play(SoundManager::SoundType::TutorialMessage);
	}

	//テキストの幅を図っておく
	int lineCount = 0;//使わないが関数が必要とするので準備
	GetDrawStringSizeToHandle(
		&m_textWidth, &m_textHeight,
		&lineCount, m_hintText.c_str(),
		static_cast<int>(m_hintText.size()), m_textFontHandle
	);

	//箱の位置を決める
	CalcBoxRect();

	//スキャンラインの準備
	InitScanline();
	//外側の光彩の準備
	InitGlow();
}

void TutorialMessageScene::Update()
{
	InputManager& input = InputManager::GetInstance();
	m_frame++;
	//スキャンラインを動かす
	UpdateScanline();

	//表示する文字数をどんどん増やす
	//char_appear_frameごとに1文字ずつ増やす
	if (m_frame % char_appear_frame == 0)
	{
		m_shownCharCount++;
	}
	//元の表示すべき文字数を超えないようにする
	m_shownCharCount = std::min(m_shownCharCount, m_hintText.size());

	//まだ文字が全部出ていない間にAボタンを押したら全部の文字が出るようにする
	if (!CanClose())
	{
		if (input.IsTriggered(InputEvent::ok))
		{
			m_shownCharCount = m_hintText.size();
			//returnしないとメッセージが閉じてしまうので
			//1度目のokでは文字を全部表示するだけで処理を終える
			return;
		}
	}

	//テキストが全部表示され切った場合も音を閉じる
	if (m_shownCharCount == m_hintText.size())
	{
		StopMessageSound();
	}

	//OKボタンが押されたら閉じる(PopScene)
	if ((input.IsTriggered(InputEvent::ok) &&
		CanClose()))
	{
		//メッセージの音は長いので、閉じたら止める
		StopMessageSound();
		m_controller.PopScene();
	}
}

void TutorialMessageScene::StopMessageSound()
{
	if (std::shared_ptr<SoundManager> pSoundManager = m_pSoundManager.lock())
	{
		pSoundManager->Stop(SoundManager::SoundType::TutorialMessage);
	}
}

void TutorialMessageScene::CalcBoxRect()
{
	//画面サイズ
	const auto& wsize = Application::GetInstance().GetWindowSize();
	float uiScale = Application::GetInstance().GetUIScale();
	//ボックスからの余白
	int margin = static_cast<int>(message_text_margin * uiScale);

	//箱の幅の半分(文字の幅の半分+余白。ただし最小の幅より狭くはしない)
	int boxHalfWidth = std::max(
		m_textWidth / 2 + margin,
		static_cast<int>(message_box_min_width * uiScale) / 2);

	//左右は中央固定
	//上下は下端が固定
	m_boxRect.left = wsize.width / 2 - boxHalfWidth;							//画面の中心 - 箱の幅の半分
	m_boxRect.right = wsize.width / 2 + boxHalfWidth;							//画面の中心 + 箱の幅の半分
	m_boxRect.top = static_cast<int>(wsize.height * message_box_start_y_ratio);	//上端は固定
	m_boxRect.bottom = m_boxRect.top +  (m_textHeight + margin * 2);			//上端 + (文字の高さ + margin * 2)
}

void TutorialMessageScene::Draw()
{
	//スキャンラインをかけるため、オフスクリーンに描く
	BeginScanline();
	//枠とメッセージ
	DrawMessageBox();
	//外側の光彩と一緒に、スキャンラインをかけて画面に描く
	EndScanline();

	if (CanClose())
	{
		//箱の右下の角にAボタン
		DrawNextButton();
	}
}

void TutorialMessageScene::DrawMessageBox()
{
	//ボックスからの余白
	int margin = static_cast<int>(message_text_margin * Application::GetInstance().GetUIScale());

	//文字の書き始め
	int textX = m_boxRect.left + margin;
	int textY = m_boxRect.top + margin;

	//黒いボックスの上にメッセージを表示
	DrawBox(m_boxRect.left, m_boxRect.top, m_boxRect.right, m_boxRect.bottom, 0x000000, true);
	//背景の縁に緑の枠線(背景の後に描いて上に重ねる)
	DrawBox(m_boxRect.left, m_boxRect.top, m_boxRect.right, m_boxRect.bottom,
		message_frame_color, false, message_frame_thickness);
	//現在表示可能な文字数まで表示する
	std::wstring shownText = m_hintText.substr(0, m_shownCharCount);
	DrawStringToHandle(textX, textY, shownText.c_str(), 0xffffff, m_textFontHandle);
}

void TutorialMessageScene::DrawNextButton()
{
	//UIのスケール
	float uiScale = Application::GetInstance().GetUIScale();

	//Aボタンの画像
	int buttonAGraphH = ResourceLoader::GetInstance().GetGraphic(
		ResourceLoader::GraphicID::ButtonA);

	//箱の右下の角にAボタン画像を表示
	DrawRotaGraph(
		m_boxRect.right,
		m_boxRect.bottom,
		next_prompt_scale * uiScale, 0.0, buttonAGraphH, true
	);
}

SceneID TutorialMessageScene::GetSceneID() const
{
	//ゲーム中に出るシーンなのでゲームとする
	return SceneID::Game;
}

bool TutorialMessageScene::CanClose() const
{
	return (m_frame >= close_enable_frame) &&
		m_shownCharCount == m_hintText.size();
}

void TutorialMessageScene::InitScanline()
{
	//メッセージの枠を描くためのオフスクリーンを作成
	const auto& wsize = Application::GetInstance().GetWindowSize();
	m_screenH = MakeScreen(wsize.width, wsize.height, true);

	//グリッチシェーダをロード
	m_glitchPSH = LoadPixelShader(L"GlitchPS.pso");
	assert(m_glitchPSH >= 0);

	//シェーダバッファを作成
	m_cbufferGlitch = CreateShaderConstantBuffer(sizeof(GlitchBuffer));
	m_pCBuffGlitchData = static_cast<GlitchBuffer*>(GetBufferShaderConstantBuffer(m_cbufferGlitch));

	//スキャンラインを入れる周期をシェーダに渡す
	m_pCBuffGlitchData->time = 0.0f;
	m_pCBuffGlitchData->scanlineFrequency = scanline_frequency;
	UpdateShaderConstantBuffer(m_cbufferGlitch);
}

void TutorialMessageScene::InitGlow()
{
	//外側の光彩用のオフスクリーンを作成
	const auto& wsize = Application::GetInstance().GetWindowSize();
	m_glowH = MakeScreen(wsize.width, wsize.height, true);

	//枠の色を赤・緑・青に分ける
	int red = 0;
	int green = 0;
	int blue = 0;
	GetColor2(message_frame_color, &red, &green, &blue);

	//まわりは枠と同じ色の透明にしておく
	FillGraph(m_glowH, red, green, blue, 0);
	//箱と同じ大きさの四角を枠の色で塗る
	FillRectGraph(
		m_glowH,
		m_boxRect.left, m_boxRect.top,
		m_boxRect.right - m_boxRect.left, m_boxRect.bottom - m_boxRect.top,
		red, green, blue
	);

	//2回ぼかして光彩にする
	GraphFilter(m_glowH, DX_GRAPH_FILTER_GAUSS, glow_blur_range, glow_blur_strength);
	GraphFilter(m_glowH, DX_GRAPH_FILTER_GAUSS, glow_blur_range, glow_blur_strength);
}

void TutorialMessageScene::UpdateScanline()
{
	//シェーダに時間を渡す
	m_pCBuffGlitchData->time = m_frame * time_speed;
	UpdateShaderConstantBuffer(m_cbufferGlitch);
}

void TutorialMessageScene::BeginScanline()
{
	//描画先を変えてもカメラの設定を残す
	SetUseSetDrawScreenSettingReset(false);
	//描画先をオフスクリーンにする
	SetDrawScreen(m_screenH);
	ClearDrawScreen();
}

void TutorialMessageScene::EndScanline()
{
	//描画先を戻す
	SetDrawScreen(DX_SCREEN_BACK);
	SetUseSetDrawScreenSettingReset(true);

	//グリッチシェーダを通して描画
	const auto& wsize = Application::GetInstance().GetWindowSize();
	SetUsePixelShader(m_glitchPSH);
	SetShaderConstantBuffer(m_cbufferGlitch, DX_SHADERTYPE_PIXEL, ShaderRegister::glitch_buffer);
	//外側の光彩(箱の後ろに描いて、外にはみ出した分だけ見せる)
	DrawGraphToShaderByCenter(
		wsize.width * 0.5f,
		wsize.height * 0.5f,
		1.0, m_glowH, glow_alpha
	);
	//枠とメッセージ
	DrawGraphToShaderByCenter(
		wsize.width * 0.5f,
		wsize.height * 0.5f,
		1.0, m_screenH
	);
	//シェーダを解除
	SetUsePixelShader(-1);
	SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, ShaderRegister::glitch_buffer);
}
