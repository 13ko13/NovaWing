#pragma once
#include <array>
#include <memory>

#include "Scene.h"

class SoundManager;

/// <summary>
/// オプション画面(ポーズの上に重ねる)
/// チャージショットの撃ち方と、効果音・BGMの音量を変える
/// </summary>
class OptionScene : public Scene
{
public:
	//pSoundManagerはポーズから渡す(GameSceneが所有するものを借りる)
	//音量を変えたときに、鳴っているBGMなどにもすぐ反映するために使う
	OptionScene(
		SceneController& controller,
		std::weak_ptr<SoundManager> pSoundManager);
	~OptionScene();

	void Init() override;
	void Update() override;
	void Draw() override;
	SceneID GetSceneID() const override;//自身のシーンIDを返す

private:
	//選択肢
	enum class Select
	{
		ChargeShootType,//チャージショットの撃ち方
		SEVolume,//効果音の音量
		BGMVolume,//BGMの音量
		BackPause,//ポーズに戻る
		Max,//最大
	};

	//左右の入力で、選んでいる選択肢の設定を変える(direction:左なら-1、右なら+1)
	void ChangeSetting(int direction);

	//音量のスライダーを描く
	//centerX,centerYとscaleは選択肢の画像と同じものを渡す
	//cursorWipeProgressは、カーソルが乗っているときの画像のワイプの進み具合(乗っていなければ0)
	void DrawVolumeSlider(
		float centerX, float centerY, float scale,
		int volumeLevel, bool isOnCursor, float cursorWipeProgress) const;

private:
	Select m_select = Select::ChargeShootType;//現在の選択肢
	Select m_prevSelect = Select::ChargeShootType;//前のフレームの選択肢
	std::array<float, static_cast<size_t>(Select::Max)> m_wipeProgress = {};

	int m_glitchPSH = -1;
	struct GlitchBuffer
	{
		float time;
		float scanlineFrequency;
		float dummy[2];
	};
	int m_cbufferGlitch = -1;
	GlitchBuffer* m_pCBuffGlitchData = nullptr;
	int m_frame = 0;
	int m_selectOpenFrame = 0;//選択肢が開く演出のフレーム

	//サウンドマネージャーへのポインタ(GameSceneが所有するものを借りている)
	std::weak_ptr<SoundManager> m_pSoundManager;
};
