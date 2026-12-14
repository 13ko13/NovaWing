#pragma once

#include "Scene.h"
#include <string>
#include <memory>

class SoundManager;
class TutorialMessageScene : public Scene
{
public:
	TutorialMessageScene(SceneController& controller,
		const std::wstring& hintText,
		std::weak_ptr<SoundManager> pSoundManager);
	virtual ~TutorialMessageScene();

	//初期化
	void Init() override;
	//更新
	void Update() override;
	//描画
	void Draw() override;
	//自身のシーンIDを返す
	SceneID GetSceneID() const override;

private:
	//メッセージを閉じることができるか
	bool CanClose() const;
	//メッセージの音を止める
	void StopMessageSound();

private:
	//テキストのフォントハンドル
	int m_textFontHandle = -1;
	//ヒントテキスト
	std::wstring m_hintText;

	//経過フレーム用
	int m_frame = 0;

	//メッセージの音を鳴らすための音のマネージャー(ゲームシーンのものを借りる)
	std::weak_ptr<SoundManager> m_pSoundManager;

	//今の表示文字数
	size_t m_shownCharCount = 0;

	//ヒントテキストの幅
	int m_textWidth = 0;
	//ヒントテキストの高さ
	int m_textHeight = 0;
};