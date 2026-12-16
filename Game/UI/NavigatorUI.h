#pragma once
#include <string>
#include "Game/UI/UIBase.h"

class NavigatorUI : public UIBase
{
public:
	NavigatorUI();
	virtual ~NavigatorUI();

	void Update() override;
	void Draw() override;

	//表示したい文字列と表示するフレーム数を受け取る
	void Start(std::wstring text, int totalFrame);

private:
	//表示したい文字
	std::wstring m_text;
	//表示するフレーム
	int m_totalFrame = 0;
	
	//表示フェーズ
	enum class Phase
	{
		None,	//非表示
		Show,	//表示中
		Hiding,	//非表示にする途中
	};
	Phase m_phase = Phase::None;
};
