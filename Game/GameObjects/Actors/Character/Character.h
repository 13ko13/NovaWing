#pragma once
#include <set>
#include <algorithm>

#include "../Actor.h"
#include "DamageSource.h"
#include "Game/GameContext.h"

class CameraBase;
class OutlineRenderer;
/// <summary>
/// HPを持つキャラクター
/// </summary>
class Character : public Actor
{
public:
	Character(ResourceLoader::ModelID modelID,
		const GameContext& context,
		int maxHealth = 100);
	virtual ~Character();
	virtual void Update() override;
	virtual void Draw() = 0;
	virtual void TakeDamage(int damage) = 0;//ダメージを受ける

	//タイムスケールの対象か
	virtual bool IsAffectedByTimeScale() const { return true; }

	//HP
	int GetHealth() const { return m_health; }//HPを取得
	//最大HPを取得
	int GetMaxHealth() const;

#ifdef _DEBUG
	//デバッグ用:HPを直接設定する(0〜最大HPに収める。死亡処理などは通らない)
	void DebugSetHealth(int health) { m_health = std::clamp(health, 0, m_maxHealth); }
#endif

	//既にそのダメージ源から受けているか
	bool IsTakingDamageFrom(const DamageSource& source) const;
	//そのダメージ源から受け始めたことを記録する
	void StartTakingDamage(const DamageSource& source);
	//そのダメージ源から受けなくなったことを記録する
	void OnLeaveDamaging(const DamageSource& source);

	//赤くし始める関数
	void StartDamageEffect();
	//ダメージの色を更新する
	void UpdateDamageEffColor();

protected:
	//機体情報
	int m_health = 100;//体力
	float m_attackPower = 1.0f;//攻撃力
	//最大体力
	int m_maxHealth = 100;

	//ダメージの発生源のセット
	std::set<DamageSource> m_damageSources;

	//赤くなってからのフレーム
	int m_redFrame = 0;

	//アウトラインを描く担当(GameSceneから借りる)
	std::weak_ptr<OutlineRenderer> m_pOutlineRenderer;

protected:
	/// <summary>
	/// アウトラインを描く
	/// UpdateShaderMatrixDataで行列を更新した後、モデルを描く直前に呼ぶ
	/// </summary>
	/// <param name="isSkinned">スキンメッシュ(ボーンで部品を動かす)モデルか</param>
	void DrawOutline(bool isSkinned = false);
	//フレームごとにアウトラインを描く(DrawFrameWithLightingで描くモデル用)
	void DrawOutlineByFrame();

};