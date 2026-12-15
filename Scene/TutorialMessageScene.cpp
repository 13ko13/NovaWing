#define NOMINMAX
#include <DxLib.h>
#include <algorithm>

#include "TutorialMessageScene.h"
#include "Main/Application.h"
#include "Manager/ResourceLoader.h"
#include "Manager/InputManager.h"
#include "Manager/SoundManager.h"
#include "SceneController.h"

namespace
{
	//メッセージの箱の下端の位置(画面の高さに対する割合)
	constexpr float message_box_end_y_ratio = 0.95f;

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
}

void TutorialMessageScene::Update()
{
	InputManager& input = InputManager::GetInstance();
	m_frame++;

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

void TutorialMessageScene::Draw()
{
	//画面サイズ
	const auto& wsize = Application::GetInstance().GetWindowSize();
	float uiScale = Application::GetInstance().GetUIScale();
	//ボックスからの余白
	int margin = static_cast<int>(message_text_margin * uiScale);

	//ボックスの描画位置
	int boxLeft;
	int boxRight;
	int boxTop;
	int boxBottom;
	//箱の幅の半分(文字の幅の半分+余白。ただし最小の幅より狭くはしない)
	int boxHalfWidth = std::max(
		m_textWidth / 2 + margin,
		static_cast<int>(message_box_min_width * uiScale) / 2);

	//左右は中央固定
	//上下は下端が固定
	boxLeft = wsize.width / 2 - boxHalfWidth;								//画面の中心 - 箱の幅の半分
	boxRight = wsize.width / 2 + boxHalfWidth;								//画面の中心 + 箱の幅の半分
	boxBottom = static_cast<int>(wsize.height * message_box_end_y_ratio);	//下端は固定
	boxTop = boxBottom - (m_textHeight + margin * 2 );						//下端-(文字の高さ+余白 * 2)

	//文字の書き始め
	int textX = boxLeft + margin;
	int textY = boxTop + margin;

	//黒いボックスの上にメッセージを表示
	DrawBox(boxLeft, boxTop, boxRight, boxBottom, 0x000000, true);
	//背景の縁に緑の枠線(背景の後に描いて上に重ねる)
	DrawBox(boxLeft, boxTop, boxRight, boxBottom, message_frame_color, false, message_frame_thickness);
	//現在表示可能な文字数まで表示する
	std::wstring shownText = m_hintText.substr(0, m_shownCharCount);
	DrawStringToHandle(textX, textY, shownText.c_str(), 0xffffff, m_textFontHandle);

	//Aボタンの画像
	int buttonAGraphH = ResourceLoader::GetInstance().GetGraphic(
		ResourceLoader::GraphicID::ButtonA);

	if (CanClose())
	{
		//箱の右下の角にAボタン画像を表示
		DrawRotaGraph(
			static_cast<int>(boxRight),
			static_cast<int>(boxBottom),
			next_prompt_scale * uiScale, 0.0, buttonAGraphH, true
		);
	}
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
