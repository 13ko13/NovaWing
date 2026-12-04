#pragma once
#include <array>
#include <memory>

#include "Scene.h"

class SoundManager;

/// <summary>
/// ステージセレクト
/// タイトルの上に積んで使う(後ろにタイトル画面が見えたままになる)
/// </summary>
class StageSelectScene : public Scene
{
public:
	//pSoundManagerはTitleSceneから渡す
	//(タイトルBGMを鳴らし続けたいので、TitleSceneが持っているものをweak_ptrで借りる)
	StageSelectScene(
		SceneController& controller,
		std::weak_ptr<SoundManager> pSoundManager);
	~StageSelectScene();

	void Init() override;
	void Update() override;
	void Draw() override;
	SceneID GetSceneID() const override;//自身のシーンIDを返す

private:
	//カーソルが乗っている選択肢のワイプを進めて、それ以外を戻す
	void UpdateWipe();

	//ステージの選択肢を描画
	void DrawStageSelect(float openProgress);
	//選んでいるステージのプレビューを描画
	void DrawPreview(float openProgress);
	//チュートリアルがあるステージなら、プレビューの右上にバッジを飛び出させる
	void DrawTutorialBadge(float openProgress);
	//画面右下の「B 戻る」「A 決定」を描画
	void DrawButtonGuide(float openProgress);

private:
	//選べるステージ(並びはステージ番号と同じ。1ステージ目=0)
	enum class StageSelect
	{
		Stage1,//1ステージ目
		Stage2,//2ステージ目

		SelectMax,//選択肢の最大数
	};
	//現在プレイヤーが選んでいるステージ
	StageSelect m_selectIndex = StageSelect::Stage1;
	StageSelect m_prevSelectIdx = StageSelect::Stage1;//前のフレーム

	//各選択に対応するワイプの進行度
	std::array<float, static_cast<size_t>(StageSelect::SelectMax)> m_wipeProgress = {};

	//画面が開く演出のフレーム
	int m_openFrame = 0;

	//チュートリアルのバッジが飛び出す演出のフレーム(ステージを選び直すと0に戻る)
	int m_badgePopFrame = 0;

	//ステージを決定したか
	bool m_isDecided = false;

	//グリッチシェーダのハンドル
	int m_glitchPSH = -1;

	//グリッチシェーダに渡すためのシェーダバッファ
	struct GlitchBuffer
	{
		float time;
		float scanlineFrequency;
		float dummy[2];//16バイトアライメント
	};
	int m_cbufferGlitch = -1;
	GlitchBuffer* m_pCBuffGlitchData = nullptr;

	//フレーム計測
	int m_frame = 0;

	//サウンドマネージャーへのポインタ
	std::weak_ptr<SoundManager> m_pSoundManager;
};
