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
	//箱の位置を決める
	void CalcBoxRect();
	//枠とメッセージを描く
	void DrawMessageBox();
	//箱の右下の角にAボタンを描く
	void DrawNextButton();

	//スキャンラインの準備
	void InitScanline();
	//外側の光彩の準備
	void InitGlow();
	//スキャンラインを動かす
	void UpdateScanline();
	//描画先をオフスクリーンに切り替える
	void BeginScanline();
	//描画先を戻して、外側の光彩と一緒にスキャンラインをかけて画面に描く
	void EndScanline();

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

	//メッセージの箱の位置
	struct BoxRect
	{
		int left;
		int top;
		int right;
		int bottom;
	};
	BoxRect m_boxRect = {};

	//メッセージの枠を1枚の画像にするためのオフスクリーン
	int m_screenH = -1;
	//外側の光彩用のぼかした画像
	int m_glowH = -1;

	//メッセージにかけるグリッチシェーダのハンドル
	int m_glitchPSH = -1;

	//グリッチシェーダに渡すためのシェーダバッファ
	struct GlitchBuffer
	{
		float time;
		float scanlineFrequency;//スキャンラインを入れる周期(数字が大きいほど周期が短い)
		float dummy[2];//16バイトアライメント
	};
	int m_cbufferGlitch = -1;
	GlitchBuffer* m_pCBuffGlitchData = nullptr;
};