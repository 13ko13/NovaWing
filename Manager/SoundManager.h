#pragma once
#include <string>
#include <map>

#include "Manager/ResourceLoader.h"

class SoundManager
{
public:
	enum class SoundType
	{
		//タイトル
		TitleBoost,//タイトルでのブースト音
		Decision,//決定音
		OnCursor,//カーソルが乗った時の音
		TitleLogoImpact,//タイトルロゴ出現時の衝撃音
		TitleBGM,//タイトルBGM

		//プレイヤー
		NormalShoot,//ノーマルショット
		PlayerDeath,//プレイヤー死亡
		PlayerDamage,//プレイヤーダメージ
		ChargeShoot,//チャージショット
		Brake,//ブレーキ
		Boost,//ブースト
		ChargeComplete,//チャージ完了
		Charging,//チャージ中
		Somersoult,//宙返り

		//ボス
		BossMove,//ボスの着地音
		BossBeam,//ボスのビーム発射音
		BossSummon,//ボスの雑魚召喚音
		BossRecovery,//ボスの無敵シールド被弾音
		BossDamage,//ボスの被弾音
		GunshipBossDamage,//2ステージ目のボスの被弾音(音はBossDamageと同じで、音量だけ大きい)
		BossDeath,//ボスの死亡音
		BossQuake,//ボス出現前の地震音

		//浮遊敵・ワームエネミー共通
		EnemyDeath,//死亡音(爆発音)
		EnemyShoot,//弾発射音

		//浮遊敵
		FloatingBoot,//activeになるときの音

		//BGM
		GameBGM,//ゲームBGM
		BossBGM,//ボスBGM
		ResultBGM,//リザルトBGM
		GameoverBGM,//ゲームオーバーBGM

		//リザルト
		DataAppear,//カーテン演出音
		ScoreCount,//スコア加算音

		//敵共通
		EnemyHit,//弾が当たった(倒していない)時の音

		//プレイヤー
		ChargeExplosion,//チャージショットの爆発音
		BarrelRoll,//横回転(バレルロール)の音
		CounterSuccess,//カウンター成功の音
		CounterSlow,//カウンター中のスローの音
		LockOn,//ロックオンの音

		//2ステージ目のボス
		GunshipRocket,//ロケット発射音
		GunshipNet,//網の音
		GunshipShutter,//扉が閉まる音
		GunshipShutterSlam,//扉が閉まりきった時の衝撃音
		GunshipMove,//移動音

		//ゲーム全体
		Warning,//WARNINGの音
		Rain,//雨の音(2ステージ目)

		//チュートリアル
		TutorialTaskAppear,//課題が出た時の音
		TutorialTaskSuccess,//課題に成功した時の音
		TutorialMessage,//メッセージが出た時の音
	};

public:
	SoundManager();
	~SoundManager();

	/// <summary>
	/// 初期化
	/// </summary>
	void Init();

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// 音をフェードインさせながら再生する
	/// </summary>
	/// <param name="soundType">再生する音の種類</param>
	/// <param name="duration">フェードインにかける時間</param>
	/// <param name="loop">ループするかどうか</param>
	void PlayFadeIn(SoundType soundType, float duration, bool loop = false);
	
	/// <summary>
	/// 音をフェードアウトさせながら停止する
	/// </summary>
	/// <param name="soundType">停止する音の種類</param>
	/// <param name="duration">フェードアウトにかける時間</param>
	void FadeOut(SoundType soundType, float duration);

	/// <summary>
	/// 再生(ループするとき)
	/// </summary>
	/// <param name="soundType">種類</param>
	/// <param name="loop">ループするかどうか(指定しないとループしない)</param>
	/// <param name="isOnce">既に再生中なら重ねて鳴らさないようにするか</param>
	void Play(SoundType soundType, bool loop = false, bool isOnce = false);

	/// <summary>
	/// 指定の音を停止する
	/// </summary>
	/// <param name="type">音の種類</param>
	void Stop(SoundType type);

	/// <summary>
	/// すべての音を停止させる
	/// </summary>
	void StopAll();

	/// <summary>
	/// 音量を変更
	/// </summary>
	/// <param name="type">音の種類</param>
	/// <param name="volume">音量</param>
	void SetVolume(SoundType type, int volume);

	/// <summary>
	/// オプションの音量(効果音・BGM)を、鳴っている音にもすぐ反映する
	/// </summary>
	void ApplyVolumeSetting();

private:
	//データの初期化
	void InitData(
		SoundType type, 
		ResourceLoader::SoundID soundID,
		bool isLoaded,
		int volume, bool isLoop);

private:
	//フェードの状態
	enum class FadeState
	{
		FadeIn,//フェードイン中
		FadeOut,//フェードアウト中
		None,//フェードしていない
	};

private:
	//音に必要なデータをまとめた構造体
	struct SoundData
	{
		int handle = -1;//サウンドハンドル
		int volume = 255;//0～255
		bool isLoop = false;//デフォルトのループ設定
		bool loaded = false;//ロード済みフラグ
		bool isBGM = false;//BGMか(falseなら効果音。オプションのどちらの音量を掛けるかに使う)

		//フェードに使うデータ
		FadeState fadeState = FadeState::None;//フェードの状態
		int currentVolume = 0;//現在の音量
		int targetVolume = 255;//目標の音量
		float fadeDuration = 0.0f;//フェードにかける時間
		float fadeTimer = 0.0f;//フェードの経過時間
	};

	//SoundTypeをキー、SoundDataを値とするマップ
	std::map<SoundType, SoundData> m_sounds;

private:
	//実際に鳴らす音量(音ごとの音量に、オプションの効果音・BGMの音量を掛けたもの)
	int GetAppliedVolume(const SoundData& data) const;
};

