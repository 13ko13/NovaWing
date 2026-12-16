#pragma once
#include <string>

#include "UIBase.h"

struct Vector2;
class TutorialUI : public UIBase
{
public:
	TutorialUI();
	virtual ~TutorialUI();
	void Draw() override;
	void Update() override;
	/// 表示を開始する
	/// 表示中で無視したときはfalse、表示を始めたときはtrueを返す(音を1回だけ鳴らすため)
	bool OnStart(const std::wstring& taskText);
	/// タスクを成功
	void OnSuccess();
	/// 表示終了
	void OnEnd();

private:
	//スライド演出の進み具合(0～1)
	float GetSlideProgress() const;
	//成功したか(消えていく間も成功のまま)
	bool IsSuccess() const;
	//背景と枠を描く
	void DrawTaskBox(float boxLeft, float boxRight);
	//チェックボックスと文字を描く
	void DrawCheckBoxAndText(float boxLeft);
	//チェックマークを描く
	void DrawCheckMark(const Vector2& checkBoxPos);

	//スキャンラインの準備
	void InitScanline();
	//スキャンラインを動かす
	void UpdateScanline();
	//描画先をオフスクリーンに切り替える
	void BeginScanline();
	//描画先を戻して、スキャンラインをかけて画面に描く
	void EndScanline();

private:
	std::wstring m_taskText;
	//今の状態
	enum class TaskDrawState
	{
		Hide,//非表示
		SlideIn,//スライド演出に入る
		Show,//表示
		Success,//成功
		SlideOut,//スライド演出しながら消える
	};
	TaskDrawState m_taskDrawState = TaskDrawState::Hide;

	//タスク表示用のフォントハンドル
	int m_taskFontHandle = -1;

	//チェックマークのアニメーション用フレーム
	int m_checkAnimFrame = 0;

	//文字の幅
	int m_textWidth = 0;

	//右から出てくる演出のためのフレーム
	int m_slideAnimFrame = 0;

	//スキャンラインを動かすためのフレーム
	int m_frame = 0;

	//タスクの枠を1枚の画像にするためのオフスクリーン
	int m_screenH = -1;

	//UIにかけるグリッチシェーダのハンドル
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