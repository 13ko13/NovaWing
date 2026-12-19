#pragma once
#include <array>
#include "Utility/Vector2.h"

//水滴の量
enum class WaterDropEffectAmount
{
	None,//なし
	Many,//多い
	Medium,//中間
	Little//少ない
};

class WaterDropEffect
{
public:
	WaterDropEffect();
	~WaterDropEffect();

	//更新
	//水滴の量を受け取る(Noneなら全部の水滴をだんだん消す)
	void Update(WaterDropEffectAmount amount);
	//描画
	void Draw();

	//描画先を水滴用のレンダーターゲットに変更
	void ChangeWaterDropEffectRT();
	//描画先をもとに戻す
	void ChangeNormalRT();

private:
	//0.0f~1.0fの乱数を返す
	float GetRandRatio();
	//水滴を生み出す
	//index番目の水滴に位置と目標半径を入れます。
	void RespawnWaterDrop(int index);

private:
	//水滴用のピクセルシェーダーハンドル
	int m_waterDropEffectPSH = -1;
	//水滴エフェクトをかける用のレンダーターゲットハンドル
	int m_screenH = 0;

	struct WaterDropData
	{
		float radius;//半径
		Vector2 pos;//位置
		float padding;//16バイトアライメント
	};

	//画面に現れる最大水滴数
	static const int max_water_drop_count = 32;

	struct WaterDropBuffer
	{
		WaterDropData waterData[max_water_drop_count];
	};
	//水滴用の定数バッファハンドル
	int m_cbuffWaterDropH = -1;
	//水滴用の定数バッファ
	WaterDropBuffer* m_pCBuffWaterDrop = nullptr;
	//水滴ごとの目標半径
	std::array<float, max_water_drop_count> m_targetRadius = {};
};
