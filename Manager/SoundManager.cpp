#define NOMINMAX
#include "SoundManager.h"
#include <DxLib.h>
#include <algorithm>

#include "Manager/SettingManager.h"

namespace
{
	//BGMか(オプションのBGMの音量を掛ける音。それ以外は効果音の音量を掛ける)
	bool IsBGM(SoundManager::SoundType type)
	{
		switch (type)
		{
		case SoundManager::SoundType::TitleBGM:
		case SoundManager::SoundType::GameBGM:
		case SoundManager::SoundType::BossBGM:
		case SoundManager::SoundType::ResultBGM:
		case SoundManager::SoundType::GameoverBGM:
			return true;
		default:
			return false;
		}
	}

	//タイトルでのブーストの音量
	constexpr int title_boost_volume = 150;
	//カーソルが乗った時の音の音量
	constexpr int on_cursor_volume = 150;
	//タイトルロゴ出現時の衝撃音の音量
	constexpr int title_impact_volume = 150;
	//タイトルBGMの音量
	constexpr int title_bgm_volume = 150;
	//プレイヤー通常弾
	constexpr int normal_shoot_volume = 150;
	//プレイヤー死亡
	constexpr int player_death_volume = 150;
	//プレイヤーダメージ
	constexpr int player_damage_volume = 150;
	//プレイヤーチャージショット
	constexpr int player_charge_shoot_volume = 180;
	//ブレーキ
	constexpr int brake_volume = 125;
	//ブースト
	constexpr int boost_volume = 125;
	//チャージ完了
	constexpr int charge_complete_volume = 150;
	//チャージ中
	constexpr int charging_volume = 150;
	//宙返り
	constexpr int somersoult_volume = 150;

	//ボスの着地音
	constexpr int boss_move_volume = 180;
	//ボスのビーム発射音
	constexpr int boss_beam_volume = 180;
	//ボスの雑魚召喚音
	constexpr int boss_summon_volume = 150;
	//ボスの無敵シールド被弾音
	constexpr int boss_recovery_volume = 125;
	//ボスの被弾音
	constexpr int boss_damage_volume = 150;
	//2ステージ目のボスの被弾音(雨とBGMに埋もれるので1ステージ目より大きくする)
	constexpr int gunship_boss_damage_volume = 230;
	//ボスの死亡音
	constexpr int boss_death_volume = 180;
	//ボス出現前の地震音
	constexpr int boss_quake_volume = 160;

	//浮遊敵・ワームエネミー共通の死亡音
	constexpr int enemy_death_volume = 125;
	//浮遊敵・ワームエネミー共通の弾発射音
	constexpr int enemy_shoot_volume = 70;
	//浮遊敵がactiveになるときの音
	constexpr int floating_boot_volume = 125;

	//ゲームBGM
	constexpr int game_bgm_volume = 150;
	//ボスBGM
	constexpr int boss_bgm_volume = 150;
	//リザルトBGM
	constexpr int result_bgm_volume = 150;
	//ゲームオーバーBGM
	constexpr int gameover_bgm_volume = 150;
	//リザルトのカーテン演出音
	constexpr int data_appear_volume = 125;
	//決定音
	constexpr int decision_volume = 190;
	//リザルトのスコア加算音
	constexpr int score_count_volume = 190;

	//音量はプレイヤーへの影響の大きさで決めている
	//雑魚に弾が当たった時の音(素材が小さめなので、頻繁に鳴るが少し上げている)
	constexpr int enemy_hit_volume = 180;
	//チャージショットの爆発音
	constexpr int charge_explosion_volume = 180;
	//横回転の音
	constexpr int barrel_roll_volume = 150;
	//カウンター成功の音(一番ほめたい場面なので大きめ)
	constexpr int counter_success_volume = 210;
	//カウンター中のスローの音
	constexpr int counter_slow_volume = 220;
	//ロックオンの音
	constexpr int lock_on_volume = 130;

	//2ステージ目のボスのロケット発射音
	constexpr int gunship_rocket_volume = 170;
	//2ステージ目のボスの網の音
	constexpr int gunship_net_volume = 170;
	//2ステージ目のボスの扉が閉まる音
	constexpr int gunship_shutter_volume = 180;
	//2ステージ目のボスの扉が閉まりきった時の衝撃音(素材が小さめなので大きめ)
	constexpr int gunship_shutter_slam_volume = 230;
	//2ステージ目のボスの移動音
	constexpr int gunship_move_volume = 120;

	//WARNINGの音
	constexpr int warning_volume = 170;
	//雨の音(環境音なので一番控えめ。ただし素材が小さいので聞こえる程度には上げる)
	constexpr int rain_volume = 150;

	//チュートリアルの課題が出た時の音
	constexpr int tutorial_task_appear_volume = 210;
	//チュートリアルの課題に成功した時の音
	constexpr int tutorial_task_success_volume = 190;
	//チュートリアルのメッセージが出た時の音(素材がかなり小さいので最大にしている)
	constexpr int tutorial_message_volume = 255;
}

SoundManager::SoundManager()
{

}

SoundManager::~SoundManager()
{
	//全ての音を停止する
	StopAll();
}

void SoundManager::Init()
{
	//リソースローダーのインスタンスを取得
	auto& loader = ResourceLoader::GetInstance();

	//それぞれのハンドルを取得して設定する
	//タイトルでのプレイヤーのブースト音
	InitData(SoundType::TitleBoost,
		ResourceLoader::SoundID::TitleBoost,
		true, title_boost_volume, false);
	//カーソルが乗った時の音
	InitData(SoundType::OnCursor,
		ResourceLoader::SoundID::OnCursor,
		true, on_cursor_volume, false);
	//決定音
	InitData(SoundType::Decision,
		ResourceLoader::SoundID::Decision,
		true, decision_volume, false);
	//タイトルロゴ出現時の衝撃音
	InitData(SoundType::TitleLogoImpact,
	ResourceLoader::SoundID::TitleLogoImpact,
	true, title_impact_volume, false);
	//タイトルBGM
	InitData(SoundType::TitleBGM,
	ResourceLoader::SoundID::TitleBGM,
	true, title_bgm_volume, true);

	//プレイヤー通常弾
	InitData(SoundType::NormalShoot,
	ResourceLoader::SoundID::NormalShoot,
	true, normal_shoot_volume, false);
	//プレイヤー死亡
	InitData(SoundType::PlayerDeath,
	ResourceLoader::SoundID::PlayerDeath,
	true, player_death_volume, false);
	//プレイヤーダメージ
	InitData(SoundType::PlayerDamage,
	ResourceLoader::SoundID::PlayerDamage,
	true, player_damage_volume, false);
	//チャージショット
	InitData(SoundType::ChargeShoot,
	ResourceLoader::SoundID::ChargeShoot,
	true, player_charge_shoot_volume, false);
	//ブレーキ
	InitData(SoundType::Brake,
	ResourceLoader::SoundID::Brake,
	true, brake_volume, false);
	//ブースト
	InitData(SoundType::Boost,
		ResourceLoader::SoundID::Boost,
		true, boost_volume, false);
	//チャージ完了
	InitData(SoundType::ChargeComplete,
		ResourceLoader::SoundID::ChargeComplete,
		true, charge_complete_volume, false);
	//チャージ中
	InitData(SoundType::Charging,
		ResourceLoader::SoundID::Charging,
		true, charging_volume, true);
	//宙返り
	InitData(SoundType::Somersoult,
		ResourceLoader::SoundID::Somersoult,
		true, somersoult_volume, false);

	//ボスの着地音
	InitData(SoundType::BossMove,
		ResourceLoader::SoundID::BossMove,
		true, boss_move_volume, false);
	//ボスのビーム発射音
	InitData(SoundType::BossBeam,
		ResourceLoader::SoundID::BossBeam,
		true, boss_beam_volume, false);
	//ボスの雑魚召喚音
	InitData(SoundType::BossSummon,
		ResourceLoader::SoundID::BossSummon,
		true, boss_summon_volume, false);
	//ボスの無敵シールド被弾音
	InitData(SoundType::BossRecovery,
		ResourceLoader::SoundID::BossRecovery,
		true, boss_recovery_volume, false);
	//ボスの被弾音
	InitData(SoundType::BossDamage,
		ResourceLoader::SoundID::BossDamage,
		true, boss_damage_volume, false);
	//2ステージ目のボスの被弾音
	InitData(SoundType::GunshipBossDamage,
		ResourceLoader::SoundID::BossDamage,
		true, gunship_boss_damage_volume, false);
	//ボスの死亡音
	InitData(SoundType::BossDeath,
		ResourceLoader::SoundID::BossDeath,
		true, boss_death_volume, false);
	//ボス出現前の地震音
	InitData(SoundType::BossQuake,
		ResourceLoader::SoundID::BossQuake,
		true, boss_quake_volume, false);

	//浮遊敵・ワームエネミー共通の死亡音
	InitData(SoundType::EnemyDeath,
		ResourceLoader::SoundID::EnemyDeath,
		true, enemy_death_volume, false);
	//浮遊敵・ワームエネミー共通の弾発射音
	InitData(SoundType::EnemyShoot,
		ResourceLoader::SoundID::EnemyShoot,
		true, enemy_shoot_volume, false);
	//浮遊敵がactiveになるときの音
	InitData(SoundType::FloatingBoot,
		ResourceLoader::SoundID::FloatingBoot,
		true, floating_boot_volume, false);

	//ゲームBGM(ループ)
	InitData(SoundType::GameBGM,
		ResourceLoader::SoundID::GameBGM,
		true, game_bgm_volume, true);
	//ボスBGM(ループ)
	InitData(SoundType::BossBGM,
		ResourceLoader::SoundID::BossBGM,
		true, boss_bgm_volume, true);
	//リザルトBGM(ループ)
	InitData(SoundType::ResultBGM,
		ResourceLoader::SoundID::ResultBGM,
		true, result_bgm_volume, true);
	//ゲームオーバーBGM(ループ)
	InitData(SoundType::GameoverBGM,
		ResourceLoader::SoundID::GameoverBGM,
		true, gameover_bgm_volume, true);
	//リザルトのカーテン演出音
	InitData(SoundType::DataAppear,
		ResourceLoader::SoundID::DataAppear,
		true, data_appear_volume, false);
	//リザルトのスコア加算音
	InitData(SoundType::ScoreCount,
		ResourceLoader::SoundID::ScoreCount,
		true, score_count_volume, false);

	//雑魚に弾が当たった時の音
	InitData(SoundType::EnemyHit,
		ResourceLoader::SoundID::EnemyHit,
		true, enemy_hit_volume, false);
	//チャージショットの爆発音
	InitData(SoundType::ChargeExplosion,
		ResourceLoader::SoundID::ChargeExplosion,
		true, charge_explosion_volume, false);
	//横回転の音
	InitData(SoundType::BarrelRoll,
		ResourceLoader::SoundID::BarrelRoll,
		true, barrel_roll_volume, false);
	//カウンター成功の音
	InitData(SoundType::CounterSuccess,
		ResourceLoader::SoundID::CounterSuccess,
		true, counter_success_volume, false);
	//カウンター中のスローの音
	InitData(SoundType::CounterSlow,
		ResourceLoader::SoundID::CounterSlow,
		true, counter_slow_volume, false);
	//ロックオンの音
	InitData(SoundType::LockOn,
		ResourceLoader::SoundID::LockOn,
		true, lock_on_volume, false);

	//2ステージ目のボスのロケット発射音
	InitData(SoundType::GunshipRocket,
		ResourceLoader::SoundID::GunshipRocket,
		true, gunship_rocket_volume, false);
	//2ステージ目のボスの網の音
	InitData(SoundType::GunshipNet,
		ResourceLoader::SoundID::GunshipNet,
		true, gunship_net_volume, false);
	//2ステージ目のボスの扉が閉まる音
	InitData(SoundType::GunshipShutter,
		ResourceLoader::SoundID::GunshipShutter,
		true, gunship_shutter_volume, false);
	//2ステージ目のボスの扉が閉まりきった時の衝撃音
	InitData(SoundType::GunshipShutterSlam,
		ResourceLoader::SoundID::GunshipShutterSlam,
		true, gunship_shutter_slam_volume, false);
	//2ステージ目のボスの移動音
	InitData(SoundType::GunshipMove,
		ResourceLoader::SoundID::GunshipMove,
		true, gunship_move_volume, false);

	//WARNINGの音
	InitData(SoundType::Warning,
		ResourceLoader::SoundID::Warning,
		true, warning_volume, false);
	//雨の音(ループ)
	InitData(SoundType::Rain,
		ResourceLoader::SoundID::Rain,
		true, rain_volume, true);

	//チュートリアルの課題が出た時の音
	InitData(SoundType::TutorialTaskAppear,
		ResourceLoader::SoundID::TutorialTaskAppear,
		true, tutorial_task_appear_volume, false);
	//チュートリアルの課題に成功した時の音
	InitData(SoundType::TutorialTaskSuccess,
		ResourceLoader::SoundID::TutorialTaskSuccess,
		true, tutorial_task_success_volume, false);
	//チュートリアルのメッセージが出た時の音
	InitData(SoundType::TutorialMessage,
		ResourceLoader::SoundID::TutorialMessage,
		true, tutorial_message_volume, false);
}

void SoundManager::Update()
{
	for (auto& [type, data] : m_sounds)
	{
		if (data.fadeState == FadeState::None) continue;//フェードしてないならスキップ

		//フェードの経過時間を更新する
		data.fadeTimer++;

		if (data.fadeState == FadeState::FadeIn)
		{
			//targetVolumeに向かってcurrentVolumeを増やす
			//fadeの進行度割合に応じてcurrentVolumeを更新する
			data.currentVolume = static_cast<int>(data.fadeTimer / data.fadeDuration * data.targetVolume);
			//音量が255を超えないようにする
			data.currentVolume = std::min(data.currentVolume, data.targetVolume);

			//currentVolumeがtargetVolumeに達したらフェードイン完了
			if (data.currentVolume >= data.targetVolume)
			{
				data.currentVolume = data.targetVolume;//currentVolumeをtargetVolumeに合わせる
				//音量を変更する
				data.fadeState = FadeState::None;//フェード状態をNoneにする
			}
			ChangeVolumeSoundMem(data.currentVolume, data.handle);
		}
		else if (data.fadeState == FadeState::FadeOut)
		{
			//targetVolumeに向かってcurrentVolumeを減らす
			data.currentVolume = static_cast<int>(GetAppliedVolume(data) * (1.0f - data.fadeTimer / data.fadeDuration));
			//音量を変更する
			ChangeVolumeSoundMem(data.currentVolume, data.handle);
			//currentVolumeが0になったらフェードアウト完了
			if (data.currentVolume <= 0)
			{
				data.currentVolume = 0;//currentVolumeを0に合わせる
				//音を停止する
				StopSoundMem(data.handle);
				data.fadeState = FadeState::None;//フェード状態をNoneにする
			}
		}
	}
}

void SoundManager::PlayFadeIn(SoundType soundType, float duration, bool loop)
{
	//ロードされていなかったら以降の処理をスキップ
	auto it = m_sounds.find(soundType);
	if (it == m_sounds.end() || !it->second.loaded) return;

	//サウンドのデータを取得する
	auto& data = it->second;

	//フェードインの設定をする
	data.fadeState = FadeState::FadeIn;//フェード状態をフェードインにする
	data.currentVolume = 0;//現在の音量を0にする
	data.targetVolume = GetAppliedVolume(data);//目標の音量をデータの音量(オプションの音量を掛けたもの)にする
	data.fadeTimer = 0.0f;//フェードの経過時間を0にする
	data.fadeDuration = duration;//フェードにかける時間を設定する

	//音を再生する
	ChangeVolumeSoundMem(0, data.handle);//音量を0にする
	PlaySoundMem(
		data.handle,
		loop ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK,//loopがtrueならループそうじゃないならバック再生
		true);
}

void SoundManager::FadeOut(SoundType soundType, float duration)
{
	//ロードされていなかったら以降の処理をスキップ
	auto it = m_sounds.find(soundType);
	if (it == m_sounds.end() || !it->second.loaded) return;

	//サウンドのデータを取得する
	auto& data = it->second;

	//フェードアウトの設定をする
	data.fadeState = FadeState::FadeOut;//フェード状態をフェードアウトにする
	data.currentVolume = GetAppliedVolume(data);//現在の音量をデータの音量(オプションの音量を掛けたもの)にする
	data.targetVolume = 0;//目標の音量を0にする
	data.fadeTimer = 0.0f;//フェードの経過時間を0にする
	data.fadeDuration = duration;//フェードにかける時間を設定する
}

void SoundManager::Play(SoundType soundType, bool loop, bool isOnce)
{
	//ロードされていなかったら以降の処理をスキップ
	auto it = m_sounds.find(soundType);
	if (it == m_sounds.end() || !it->second.loaded) return;

	auto& data = it->second;
	//フェード状態をリセットする
	data.fadeState = FadeState::None;
	//音量をデフォルトの音量(オプションの音量を掛けたもの)に戻す
	ChangeVolumeSoundMem(GetAppliedVolume(data), data.handle);

	//既に再生中なら再生しない
	if (data.isLoop && CheckSoundMem(data.handle) == 1) return;

	//isOnce指定時は、既に再生中なら重ねて鳴らさない
	if (isOnce && CheckSoundMem(data.handle) == 1) return;

	PlaySoundMem(
		data.handle,
		loop ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK,
		true);
}

void SoundManager::Stop(SoundType type)
{
	auto it = m_sounds.find(type);
	if (it == m_sounds.end() || !it->second.loaded) return;

	//指定した音を停止させる
	StopSoundMem(it->second.handle);
}

void SoundManager::StopAll()
{
	for (auto& sound : m_sounds)
	{
		//すべての音を停止する
		StopSoundMem(sound.second.handle);
	}
}

void SoundManager::SetVolume(SoundType type, int volume)
{
	auto it = m_sounds.find(type);
	if (it == m_sounds.end()) return;

	auto& data = it->second;
	//音量を矯正
	data.volume = std::clamp(volume, 0, 255);

	//ちゃんとロードされてたら音量を変更する
	if (data.loaded && data.handle != -1)
	{
		ChangeVolumeSoundMem(GetAppliedVolume(data), data.handle);
	}
}

void SoundManager::ApplyVolumeSetting()
{
	for (auto& [type, data] : m_sounds)
	{
		if (!data.loaded) continue;

		//フェードイン中は、目標の音量だけ変える(音量はUpdateで目標に向かって上がる)
		//フェードアウト中は、Updateで毎回オプションの音量から計算しているので何もしない
		if (data.fadeState == FadeState::FadeIn)
		{
			data.targetVolume = GetAppliedVolume(data);
			continue;
		}
		if (data.fadeState == FadeState::FadeOut) continue;

		ChangeVolumeSoundMem(GetAppliedVolume(data), data.handle);
	}
}

int SoundManager::GetAppliedVolume(const SoundData& data) const
{
	const SettingManager& setting = SettingManager::GetInstance();
	//BGMならBGMの音量、それ以外は効果音の音量を掛ける
	float rate = setting.GetSEVolumeRate();
	if (data.isBGM)
	{
		rate = setting.GetBGMVolumeRate();
	}
	return static_cast<int>(data.volume * rate);
}

void SoundManager::InitData(
	SoundType type, 
	ResourceLoader::SoundID soundID,
	bool isLoaded, int volume, bool isLoop)
{
	//インスタンスを取得
	auto& loader = ResourceLoader::GetInstance();

	//引数にサウンドの種類を渡して、サウンドの情報を受け取る
	auto& soundData = m_sounds[type];
    soundData.volume = volume;//音量を設定
    soundData.isLoop = isLoop;//ループするかを設定
    soundData.isBGM = IsBGM(type);//BGMか効果音かを設定

    //そのシーンでまだ読み込まれていないサウンドは、ハンドルを取得せず未ロード扱いにする
    if (!loader.IsSoundLoaded(soundID))
    {
        soundData.loaded = false;
        soundData.handle = -1;
        return;
    }

	//IDを渡してローダーからサウンドのハンドルを受け取る
	soundData.handle = loader.GetSound(soundID);
    soundData.loaded = isLoaded;//ロード済みフラグを立てる
    ChangeVolumeSoundMem(GetAppliedVolume(soundData), soundData.handle);//音量を変更する
}
