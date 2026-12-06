#include <DxLib.h>
#include <algorithm>

#include "StageSelectScene.h"
#include "SceneID.h"
#include "SceneController.h"
#include "GameScene.h"
#include "Manager/InputManager.h"
#include "Manager/ResourceLoader.h"
#include "Manager/SoundManager.h"
#include "Main/Application.h"
#include "Constants/ShaderRegister.h"
#include "Constants/StageConfig.h"
#include "Utility/GraphShaderDraw.h"
#include "Utility/Easing.h"
#include "Utility/Vector2.h"

namespace
{
	//ステージごとの画像をまとめておく
	struct StageSelectData
	{
		ResourceLoader::GraphicID graph;//通常の選択肢画像
		ResourceLoader::GraphicID onCursorGraph;//カーソルが乗っているときの選択肢画像
		ResourceLoader::GraphicID previewGraph;//プレビュー画像
	};
	//添字、ステージ番号
	const StageSelectData stage_select_datas[] =
	{
		//1ステージ目
		{ ResourceLoader::GraphicID::Stage1, ResourceLoader::GraphicID::Stage1OnCursor, ResourceLoader::GraphicID::Stage1Preview },
		//2ステージ目
		{ ResourceLoader::GraphicID::Stage2, ResourceLoader::GraphicID::Stage2OnCursor, ResourceLoader::GraphicID::Stage2Preview },
	};

	//選択肢の割合位置x
	constexpr float select_pos_ratio_x = 0.26f;
	//選択肢の並びの中心の高さ
	constexpr float select_center_pos_ratio_y = 0.49f;
	//選択肢の並びの間隔
	constexpr float select_spacing = 0.15f;
	//選択肢画像のサイズ
	constexpr double select_graph_scale = 0.8;

	//プレビュー画像の座標
	const Vector2 preview_pos = Vector2(0.672f, 0.519f);
	//プレビュー画像のサイズ
	constexpr double preview_graph_scale = 1.0;

	//チュートリアルのバッジの座標(プレビューの右上の角に重ねる)
	const Vector2 tutorial_badge_pos = Vector2(0.885f, 0.225f);
	//チュートリアルのバッジのサイズ
	constexpr float tutorial_badge_scale = 1.0f;
	//チュートリアルのバッジの傾き(ラジアン。少し傾けてシールっぽくする)
	constexpr double tutorial_badge_angle = -0.08;
	//プレビューが描かれてからバッジが飛び出すまでのフレーム
	constexpr int badge_pop_delay_frame = 10;
	//バッジが飛び出す演出にかけるフレーム
	constexpr int badge_pop_max_frame = 12;

	//Bボタン画像の描画座標
	const Vector2 b_button_pos = Vector2(0.7969f, 0.9583f);
	//戻るのテキスト画像の描画座標
	const Vector2 back_graph_pos = Vector2(0.8281f, 0.9583f);
	//Aボタン画像の描画座標
	const Vector2 a_button_pos = Vector2(0.8984f, 0.9583f);
	//決定のテキスト画像の描画座標
	const Vector2 decide_graph_pos = Vector2(0.9297f, 0.9583f);
	//ボタンとテキスト画像のサイズ
	constexpr double button_guide_scale = 0.45;

	//画面右下のボタン案内の画像と座標をまとめておく
	struct ButtonGuideData
	{
		ResourceLoader::GraphicID graph;//画像
		Vector2 pos;//座標
	};
	const ButtonGuideData button_guide_datas[] =
	{
		{ ResourceLoader::GraphicID::ButtonB, b_button_pos },//Bボタン
		{ ResourceLoader::GraphicID::BackText, back_graph_pos },//戻る
		{ ResourceLoader::GraphicID::ButtonA, a_button_pos },//Aボタン
		{ ResourceLoader::GraphicID::DecideText, decide_graph_pos },//決定
	};

	//画面が開く演出にかけるフレーム
	constexpr int open_max_frame = 15;

	//カーソルが乗った時に何フレームで画像を切り替えるか
	constexpr int wipe_max = 15;

	//ゲームシーンに遷移するときのフェードの長さ
	constexpr float to_gamescene_fade_frame = 60.0f;

	//シェーダにフレームを渡すときに値が大きすぎるので小さくするための値
	constexpr float time_speed = 0.1f;
	//スキャンラインを入れる周期
	constexpr float scanline_frequency = 280.0f;
}

StageSelectScene::StageSelectScene(
	SceneController& controller,
	std::weak_ptr<SoundManager> pSoundManager) :
	Scene(controller),
	m_pSoundManager(pSoundManager)
{
}

StageSelectScene::~StageSelectScene()
{
	//シェーダとシェーダバッファを解放
	DeleteShader(m_glitchPSH);
	DeleteShaderConstantBuffer(m_cbufferGlitch);
}

void StageSelectScene::Init()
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

void StageSelectScene::Update()
{
	//フレーム更新
	m_frame++;
	//シェーダに時間を渡す
	m_pCBuffGlitchData->time = m_frame * time_speed;
	UpdateShaderConstantBuffer(m_cbufferGlitch);

	//画面が開く演出のフレーム更新
	if (m_openFrame < open_max_frame)
	{
		m_openFrame++;
	}

	//選んでいるステージが変わったら、バッジを最初から飛び出させ直す
	//(m_prevSelectIdxはUpdateWipeの中で更新されるので、その前に比べる)
	if (m_selectIndex != m_prevSelectIdx)
	{
		m_badgePopFrame = 0;
	}
	m_badgePopFrame++;

	//ワイプの更新
	UpdateWipe();

	//ステージを決定した後は、フェードが終わるまで何も受け付けない
	if (m_isDecided) return;

	InputManager& input = InputManager::GetInstance();

	//借りているサウンドマネージャー(TitleScene所有)
	auto pSound = m_pSoundManager.lock();

	//下入力で選択肢を下に移動(indexを増やす)
	if (input.IsTriggered(InputEvent::down))
	{
		//カーソルが乗った時の音を鳴らす
		if (pSound) pSound->Play(SoundManager::SoundType::OnCursor);

		//選択肢の最大数で割った余りを取ることで、
		//選択肢の範囲内に収める
		m_selectIndex =
			static_cast<StageSelect>(
				(static_cast<int>(m_selectIndex) + 1) %
				static_cast<int>(StageSelect::SelectMax));
	}
	//上入力で選択肢を上に移動(indexを減らす)
	if (input.IsTriggered(InputEvent::up))
	{
		//カーソルが乗った時の音を鳴らす
		if (pSound) pSound->Play(SoundManager::SoundType::OnCursor);

		//選択肢の最大数で割った余りを取ることで、
		//選択肢の範囲内に収める
		m_selectIndex =
			static_cast<StageSelect>(
				(static_cast<int>(m_selectIndex) - 1 + static_cast<int>(StageSelect::SelectMax)) %
				static_cast<int>(StageSelect::SelectMax));
	}

	//画面が開ききるまでは決定・戻るを受け付けない
	if (m_openFrame < open_max_frame) return;

	//決定入力で選んでいるステージを始める
	if (input.IsTriggered(InputEvent::ok))
	{
		//決定音を鳴らす
		//タイトルで鳴らした決定音がまだ鳴っていることがあるので、重ねない指定(isOnce)はせず頭から鳴らし直す
		//(二重の決定はm_isDecidedで防いでいる)
		if (pSound) pSound->Play(SoundManager::SoundType::Decision);

		m_isDecided = true;

		//選んでいるステージの番号でゲームシーンに遷移する
		int stageNo = static_cast<int>(m_selectIndex);
		m_controller.ChangeScene(
			std::make_shared<GameScene>(
				m_controller, stageNo), to_gamescene_fade_frame);
		return;
	}

	//Bボタンでタイトルに戻る
	if (input.IsTriggered(InputEvent::close))
	{
		//決定音を鳴らす
		if (pSound) pSound->Play(SoundManager::SoundType::Decision);

		//ステージセレクトを閉じるだけ(後ろのタイトルに戻る)
		//PopSceneで自分自身が解放されるので、この後は何もしない
		m_controller.PopScene();
		return;
	}
}

void StageSelectScene::UpdateWipe()
{
	//現在の選択肢と前のフレームの選択肢を比較して
	//変わっていたらワイプの進行度をリセット
	if (m_selectIndex != m_prevSelectIdx)
	{
		m_wipeProgress[static_cast<int>(m_selectIndex)] = 0.0f;
	}
	//選択肢が一致しているワイプ進行度を増やす
	//一致しないもののワイプ進行度を減らす
	for (int i = 0; i < static_cast<int>(StageSelect::SelectMax); i++)
	{
		//今回見たい選択肢
		StageSelect current = static_cast<StageSelect>(i);//iをStageSelectの番号としてみる
		//選択肢が一致している場合
		if (current == m_selectIndex)
		{
			m_wipeProgress[i] += 1.0f / wipe_max;
		}
		else//一致しない場合
		{
			m_wipeProgress[i] -= 1.0f / wipe_max;
		}
		m_wipeProgress[i] = std::clamp(m_wipeProgress[i], 0.0f, 1.0f);//0~1にクランプ
	}

	//前フレームの選択肢を保存
	m_prevSelectIdx = m_selectIndex;
}

void StageSelectScene::Draw()
{
	//ウィンドウサイズ
	const Size& wsize = Application::GetInstance().GetWindowSize();
	//UIの見た目の大きさをDebug/Releaseで揃えるためのスケール
	float uiScale = Application::GetInstance().GetUIScale();

	//画面が開く演出の進行度(0~1)
	float openProgress = static_cast<float>(m_openFrame) /
		static_cast<float>(open_max_frame);

	//画面全体の背景(後ろのタイトル画面を暗くする)を、開く演出に合わせてフェードインさせる
	int backgroundH = ResourceLoader::GetInstance().GetGraphic(
		ResourceLoader::GraphicID::StageSelectBackGround);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * openProgress));
	DrawRotaGraph(
		wsize.width / 2, wsize.height / 2,
		uiScale, 0.0, backgroundH, true
	);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//選択肢とプレビューにはグリッチシェーダをかける
	SetUsePixelShader(m_glitchPSH);
	SetShaderConstantBuffer(m_cbufferGlitch, DX_SHADERTYPE_PIXEL, ShaderRegister::glitch_buffer);

	DrawStageSelect(openProgress);
	DrawPreview(openProgress);

	SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, ShaderRegister::glitch_buffer);
	SetUsePixelShader(-1);

	DrawTutorialBadge(openProgress);
	DrawButtonGuide(openProgress);
}

void StageSelectScene::DrawStageSelect(float openProgress)
{
	ResourceLoader& loader = ResourceLoader::GetInstance();
	const Size& wsize = Application::GetInstance().GetWindowSize();
	float uiScale = Application::GetInstance().GetUIScale();

	//中心を基準に左右対称の範囲を計算(カーテンのように開く)
	float uvMinU = 0.5f - openProgress * 0.5f;
	float uvMaxU = 0.5f + openProgress * 0.5f;

	int selectCount = static_cast<int>(StageSelect::SelectMax);
	for (int i = 0; i < selectCount; i++)
	{
		//選択肢(i)の画像を取得
		const StageSelectData& data = stage_select_datas[i];

		//i番目の選択肢の位置(全体が縦の真ん中にそろうように計算)
		float posRatioY = select_center_pos_ratio_y -
			(selectCount - 1) * select_spacing * 0.5f +
			i * select_spacing;
		float x = wsize.width * select_pos_ratio_x;
		float y = wsize.height * posRatioY;

		//通常画像を、開く演出の範囲だけ描く
		DrawGraphToShaderByCenter(
			x, y,
			select_graph_scale * uiScale, loader.GetGraphic(data.graph),
			1.0f,
			uvMaxU, uvMinU
		);

		//選ばれている選択肢は、その上にカーソルが乗っている画像を
		//左からワイプの進み具合分だけ重ねて描く
		if (i == static_cast<int>(m_selectIndex) && m_wipeProgress[i] > 0.0f)
		{
			DrawGraphToShaderByCenter(
				x, y,
				select_graph_scale * uiScale, loader.GetGraphic(data.onCursorGraph),
				openProgress,
				m_wipeProgress[i]
			);
		}
	}
}

void StageSelectScene::DrawPreview(float openProgress)
{
	ResourceLoader& loader = ResourceLoader::GetInstance();
	const Size& wsize = Application::GetInstance().GetWindowSize();
	float uiScale = Application::GetInstance().GetUIScale();

	//選んでいるステージのプレビュー画像を
	//左からワイプの進み具合分だけ描く(ステージを切り替えると左から描き直される)
	int index = static_cast<int>(m_selectIndex);
	DrawGraphToShaderByCenter(
		wsize.width * preview_pos.x,
		wsize.height * preview_pos.y,
		preview_graph_scale * uiScale,
		loader.GetGraphic(stage_select_datas[index].previewGraph),
		openProgress,
		m_wipeProgress[index]
	);
}

void StageSelectScene::DrawTutorialBadge(float openProgress)
{
	//選んでいるステージにチュートリアルがなければ描かない
	int stageNo = static_cast<int>(m_selectIndex);
	if (!StageConfig(stageNo).HasTutorial()) return;

	//飛び出す演出の進行度(0~1)
	//プレビューが描かれるのを少し待ってから飛び出させる
	float popProgress = static_cast<float>(m_badgePopFrame - badge_pop_delay_frame) /
		static_cast<float>(badge_pop_max_frame);
	popProgress = std::clamp(popProgress, 0.0f, 1.0f);

	//まだ飛び出していなければ描かない
	if (popProgress <= 0.0f) return;

	//0から少し大きくなりすぎてから元の大きさに戻る(ポンッと飛び出す)
	float popScale = Easing::EaseOutBack(popProgress);

	const Size& wsize = Application::GetInstance().GetWindowSize();
	float uiScale = Application::GetInstance().GetUIScale();
	int badgeH = ResourceLoader::GetInstance().GetGraphic(
		ResourceLoader::GraphicID::TutorialBadge);

	//画面が開く演出に合わせてフェードインさせる
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * openProgress));
	DrawRotaGraph(
		static_cast<int>(wsize.width * tutorial_badge_pos.x),
		static_cast<int>(wsize.height * tutorial_badge_pos.y),
		tutorial_badge_scale * popScale * uiScale,
		tutorial_badge_angle, badgeH, true
	);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void StageSelectScene::DrawButtonGuide(float openProgress)
{
	ResourceLoader& loader = ResourceLoader::GetInstance();
	const Size& wsize = Application::GetInstance().GetWindowSize();
	float uiScale = Application::GetInstance().GetUIScale();

	//開く演出に合わせてフェードインさせる
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * openProgress));
	for (const ButtonGuideData& guide : button_guide_datas)
	{
		DrawRotaGraph(
			static_cast<int>(wsize.width * guide.pos.x),
			static_cast<int>(wsize.height * guide.pos.y),
			button_guide_scale * uiScale, 0.0, loader.GetGraphic(guide.graph), true
		);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

SceneID StageSelectScene::GetSceneID() const
{
	return SceneID::StageSelect;
}
