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
	void DrawCheckMark(const Vector2& checkBoxPos);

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
};