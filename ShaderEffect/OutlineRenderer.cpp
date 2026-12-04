#include <DxLib.h>
#include <cassert>

#include "OutlineRenderer.h"

namespace
{
	//読み込むシェーダーの名前
	constexpr const wchar_t* skinned_outline_vs_name = L"SkinnedOutlineVS.vso";
	constexpr const wchar_t* outline_vs_name = L"OutlineVS.vso";
	constexpr const wchar_t* outline_ps_name = L"OutlinePS.pso";
}

OutlineRenderer::OutlineRenderer()
{
	//シェーダーを読み込む
	LoadShaders();
}

OutlineRenderer::~OutlineRenderer()
{
	DeleteShader(m_outlinePSH);
	DeleteShader(m_outlineVSH);
	DeleteShader(m_skinnedOutlineVSH);
}

void OutlineRenderer::Draw(int modelHandle, bool isSkinning)
{
	BeginDraw(modelHandle, isSkinning);
	//カリングを逆にした状態でモデル描画
	MV1DrawModel(modelHandle);
	EndDraw(modelHandle);
}

void OutlineRenderer::DrawFrame(int modelHandle, int frameIndex)
{
	BeginDraw(modelHandle, false);
	//カリングを逆にした状態でそのフレームだけ描画
	MV1DrawFrame(modelHandle, frameIndex);
	EndDraw(modelHandle);
}

void OutlineRenderer::BeginDraw(int modelHandle, bool isSkinning)
{
	//独自シェーダーを使用する宣言
	MV1SetUseOrigShader(true);

	//スキニングありとなしでセットする頂点シェーダーを変える
	if (isSkinning) SetUseVertexShader(m_skinnedOutlineVSH);
	else 			SetUseVertexShader(m_outlineVSH);
	//ピクセルシェーダーをセット
	SetUsePixelShader(m_outlinePSH);

	//全メッシュのカリングを逆にする
	FlipMeshCulling(modelHandle);
}

void OutlineRenderer::EndDraw(int modelHandle)
{
	//カリングをもとに戻す
	FlipMeshCulling(modelHandle);

	//シェーダーを解除
	SetUseVertexShader(-1);
	SetUsePixelShader(-1);
	//独自シェーダーを解除
	MV1SetUseOrigShader(false);
}

void OutlineRenderer::LoadShaders()
{
	//シェーダーをセット
	m_skinnedOutlineVSH = LoadVertexShader(skinned_outline_vs_name);
	m_outlineVSH = LoadVertexShader(outline_vs_name);
	m_outlinePSH = LoadPixelShader(outline_ps_name);
	assert(m_skinnedOutlineVSH >= 0);
	assert(m_outlineVSH >= 0);
	assert(m_outlinePSH >= 0);
}

void OutlineRenderer::FlipMeshCulling(int modelHandle)
{
	//全てのメッシュのカリングを反対にする
	for(int i = 0; i < MV1GetMeshNum(modelHandle);i++)
	{
		//そのメッシュのカリングを取得
		int culling = MV1GetMeshBackCulling(modelHandle, i);
		//左回りのメッシュだったら右回りに変える、
		//右回りのメッシュだったら左回りに変える
		if (culling == DX_CULLING_RIGHT)
		{
			MV1SetMeshBackCulling(modelHandle, i, DX_CULLING_LEFT);
		}
		else if (culling == DX_CULLING_LEFT)
		{
			MV1SetMeshBackCulling(modelHandle, i, DX_CULLING_RIGHT);
		}
	}
}
