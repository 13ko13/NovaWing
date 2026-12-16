#include <DxLib.h>
#include "NavigatorUI.h"
#include "Manager/ResourceLoader.h"

NavigatorUI::NavigatorUI()
{
}

NavigatorUI::~NavigatorUI()
{
}

void NavigatorUI::Update()
{
}

void NavigatorUI::Draw()
{
	//フォントハンドル取得
	int fontHandle = ResourceLoader::GetInstance().GetFont(ResourceLoader::FontID::Task);

	switch (m_phase)
	{
	case Phase::None:
		break;
	case Phase::Show:
		DrawStringToHandle(500,500,m_text.c_str(), 0xffffff, fontHandle);
		break;
	case Phase::Hiding:
		break;
	}
}

void NavigatorUI::Start(std::wstring text, int totalFrame)
{
	m_text = text;
	m_totalFrame = totalFrame;
	m_phase = Phase::Hiding;
}
