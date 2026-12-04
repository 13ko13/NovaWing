#include <DxLib.h>

#include "Character.h"
#include "Game/GameObjects/Camera/CameraBase.h"
#include "Main/Application.h"
#include "ShaderEffect/OutlineRenderer.h"

namespace
{
	//何フレームかけて赤い状態から元の状態に戻すか
	constexpr int red_frame_max = 10;
}

Character::Character(ResourceLoader::ModelID modelID,
		const GameContext& context,
		int maxHealth) :
	Actor(modelID, context.pCamera),
	m_health(maxHealth),
	m_attackPower(1.0f),
	m_maxHealth(maxHealth),
	m_pOutlineRenderer(context.pOutlineRenderer)

{
}

Character::~Character()
{
	//処理なし
}

void Character::Update()
{
	//位置の更新
	//タイムスケールの対象かどうかで進む速度を変える
	float timeScale = Application::GetInstance().GetTimeScale();
	if (IsAffectedByTimeScale())
	{
		m_pos += m_velocity * timeScale;
	}
	else
	{
		m_pos.x += m_velocity.x;
		m_pos.y += m_velocity.y;
		m_pos.z += m_velocity.z * timeScale;
	}
}

int Character::GetMaxHealth() const
{
	return m_maxHealth;
}

bool Character::IsTakingDamageFrom(const DamageSource& source) const
{
	//setの中に同じ値があるかを探す
	//みつからなければend()を返す
	return m_damageSources.find(source) != m_damageSources.end();
}

void Character::StartTakingDamage(const DamageSource& source)
{
	//setに追加する
	m_damageSources.insert(source);
}

void Character::OnLeaveDamaging(const DamageSource& source)
{
	//setから削除する
	m_damageSources.erase(source);
}

void Character::StartDamageEffect()
{
	//赤くし始めるので、赤くなってからのフレームを1にする
	m_redFrame = 1;
}

void Character::UpdateDamageEffColor()
{
	//m_redFrameに1以上の値が入っているということはダメージを食らったということなので
	//当たってからのフレームを進めて、最初に一気に赤くしてフレームが進むごとに
	//元の色に戻したいので1からフレームの進み具合を引くことでゆっくり元の色に戻る
	if (m_redFrame > 0)
	{
		//フレームを更新
		m_redFrame++;

		//フレームの進み具合を計算
		float redAmountRate = static_cast<float>(m_redFrame) / red_frame_max;
		//1から引くことでパッと赤くなってゆっくり戻る
		//割合なので0~1の範囲に収める
		m_pCBufferDamageData->redAmount = std::clamp(
		1.0f - redAmountRate, 0.0f, 1.0f);

		//定数バッファの更新
		UpdateShaderConstantBuffer(m_cbufferDamage);
	}
}

void Character::DrawOutline(bool isSkinned)
{
	//アウトラインを描く担当がいなければ描かない
	std::shared_ptr<OutlineRenderer> pOutlineRenderer = m_pOutlineRenderer.lock();
	if (pOutlineRenderer == nullptr) return;

	//行列とカメラの情報を頂点シェーダーにセットしてから描く
	BindShaderBuffers();
	pOutlineRenderer->Draw(m_modelHandle, isSkinned);
	ReleaseShaderBuffers();
}

void Character::DrawOutlineByFrame()
{
	//アウトラインを描く担当がいなければ描かない
	std::shared_ptr<OutlineRenderer> pOutlineRenderer = m_pOutlineRenderer.lock();
	if (pOutlineRenderer == nullptr) return;

	//行列とカメラの情報を頂点シェーダーにセットしてから描く
	BindShaderBuffers();

	//フレームごとに行列が違うので、DrawFrameWithLightingと同じようにフレームごとに描く
	int frameNum = MV1GetFrameNum(m_modelHandle);
	for (int frameIndex = 0; frameIndex < frameNum; frameIndex++)
	{
		//そのフレームのローカルワールド行列をシェーダーに渡す
		m_pCbufferMatrixData->world = MV1GetFrameLocalWorldMatrix(m_modelHandle, frameIndex);
		UpdateShaderConstantBuffer(m_cbufferMatrix);

		pOutlineRenderer->DrawFrame(m_modelHandle, frameIndex);
	}

	ReleaseShaderBuffers();
}


