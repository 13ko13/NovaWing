#pragma once

/// <summary>
/// ゲームの設定を持っておくクラス(ポーズ画面の設定から変える)
/// 保存はせず、ゲームを起動している間だけ有効
/// </summary>
class SettingManager
{
public:
	//チャージショットの撃ち方
	enum class ChargeShootType
	{
		Release,//溜めきって離した時に撃つ
		PressAgain,//溜めきって離した後、もう一度押して撃つ
	};

	static SettingManager& GetInstance();

	//チャージショットの撃ち方を取得
	ChargeShootType GetChargeShootType() const { return m_chargeShootType; }
	//チャージショットの撃ち方を切り替える
	void ToggleChargeShootType();

private:
	//シングルトンなので外から作ったりコピーしたりできないようにする
	SettingManager() = default;
	SettingManager(const SettingManager&) = delete;
	SettingManager& operator=(const SettingManager&) = delete;

	//チャージショットの撃ち方(初期設定は離して撃つ)
	ChargeShootType m_chargeShootType = ChargeShootType::Release;
};
