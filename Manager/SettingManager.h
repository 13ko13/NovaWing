#pragma once

/// <summary>
/// ゲームの設定を持っておくクラス(ポーズ画面のオプションから変える)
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

	//音量の段階の最大(0〜max_volume_levelの段階で変える)
	static constexpr int max_volume_level = 10;

	static SettingManager& GetInstance();

	//チャージショットの撃ち方を取得
	ChargeShootType GetChargeShootType() const { return m_chargeShootType; }
	//チャージショットの撃ち方を切り替える
	void ToggleChargeShootType();

	//効果音の音量の段階を取得(0〜max_volume_level)
	int GetSEVolumeLevel() const { return m_seVolumeLevel; }
	//効果音の音量の段階を変える(範囲外は0〜max_volume_levelに収める)
	void SetSEVolumeLevel(int level);
	//BGMの音量の段階を取得(0〜max_volume_level)
	int GetBGMVolumeLevel() const { return m_bgmVolumeLevel; }
	//BGMの音量の段階を変える(範囲外は0〜max_volume_levelに収める)
	void SetBGMVolumeLevel(int level);

	//それぞれの音の音量に掛ける割合(0.0〜1.0)
	float GetSEVolumeRate() const;
	float GetBGMVolumeRate() const;

private:
	//シングルトンなので外から作ったりコピーしたりできないようにする
	SettingManager() = default;
	SettingManager(const SettingManager&) = delete;
	SettingManager& operator=(const SettingManager&) = delete;

	//チャージショットの撃ち方(初期設定は離して撃つ)
	ChargeShootType m_chargeShootType = ChargeShootType::Release;

	//音量の段階(初期設定は最大＝それぞれの音で決めた音量のまま)
	int m_seVolumeLevel = max_volume_level;
	int m_bgmVolumeLevel = max_volume_level;
};
