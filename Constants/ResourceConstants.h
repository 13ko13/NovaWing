#pragma once
#include <DxLib.h>

namespace
{
	//---------- モデルのパス ----------
	constexpr const wchar_t* player_model_path = L"Data/Model/Player.mv1";
	constexpr const wchar_t* floating_enemy_model_path = L"Data/Model/Drone_fix.mv1";
	constexpr const wchar_t* worm_head_model_path = L"Data/Model/Worm_fix.mv1";
	constexpr const wchar_t* rock1_model_path = L"Data/Model/Rock1.mv1";
	constexpr const wchar_t* rock2_model_path = L"Data/Model/Rock2.mv1";
	constexpr const wchar_t* rock3_model_path = L"Data/Model/Rock3.mv1";
	constexpr const wchar_t* stage_model_path = L"Data/Model/Stage.mv1";
	constexpr const wchar_t* boss_model_path = L"Data/Model/Boss.mv1";
	//2ステージ目のボス(ベース色はモデルのマテリアルに入っている)
	constexpr const wchar_t* boss2_model_path = L"Data/Model/Boss2.mv1";
	//景色用の島(地形は生成、テクスチャはPoly Haven・CC0)
	constexpr const wchar_t* scenery_islanda_model_path = L"Data/Model/Scenery/SceneryIslandA.x";
	constexpr const wchar_t* scenery_islandb_model_path = L"Data/Model/Scenery/SceneryIslandB.x";
	constexpr const wchar_t* scenery_islandc_model_path = L"Data/Model/Scenery/SceneryIslandC.x";
	//2ステージ目のビル(見た目)
	constexpr const wchar_t* building_tall_broken_model_path = L"Data/Model/Building/Building_TallBroken.mv1";
	constexpr const wchar_t* building_office_gutted_model_path = L"Data/Model/Building/Building_OfficeGutted.mv1";
	constexpr const wchar_t* building_leaning_model_path = L"Data/Model/Building/Building_Leaning.mv1";
	constexpr const wchar_t* building_collapsed_model_path = L"Data/Model/Building/Building_Collapsed.mv1";
	constexpr const wchar_t* building_antenna_tower_model_path = L"Data/Model/Building/Building_AntennaTower.mv1";
	constexpr const wchar_t* building_bridge_wreck_model_path = L"Data/Model/Building/Building_BridgeWreck.mv1";
	//2ステージ目のビル(当たり判定用の簡易モデル)
	constexpr const wchar_t* building_tall_broken_col_model_path = L"Data/Model/Building/Building_TallBroken_Col.x";
	constexpr const wchar_t* building_office_gutted_col_model_path = L"Data/Model/Building/Building_OfficeGutted_Col.x";
	constexpr const wchar_t* building_leaning_col_model_path = L"Data/Model/Building/Building_Leaning_Col.x";
	constexpr const wchar_t* building_collapsed_col_model_path = L"Data/Model/Building/Building_Collapsed_Col.x";
	constexpr const wchar_t* building_antenna_tower_col_model_path = L"Data/Model/Building/Building_AntennaTower_Col.x";
	constexpr const wchar_t* building_bridge_wreck_col_model_path = L"Data/Model/Building/Building_BridgeWreck_Col.x";
	//2ステージ目の地面
	constexpr const wchar_t* road_straight_model_path = L"Data/Model/Road/Road_Straight.mv1";
	constexpr const wchar_t* road_damaged_model_path = L"Data/Model/Road/Road_Damaged.mv1";
	constexpr const wchar_t* road_debris_model_path = L"Data/Model/Road/Road_Debris.mv1";
	constexpr const wchar_t* rail_straight_model_path = L"Data/Model/Road/Rail_Straight.mv1";
	constexpr const wchar_t* rail_damaged_model_path = L"Data/Model/Road/Rail_Damaged.mv1";
	constexpr const wchar_t* ground_rubble_model_path = L"Data/Model/Road/Ground_Rubble.mv1";
	constexpr const wchar_t* ground_side_right_model_path = L"Data/Model/Road/Ground_Side_Right.mv1";
	constexpr const wchar_t* ground_side_left_model_path = L"Data/Model/Road/Ground_Side_Left.mv1";
	constexpr const wchar_t* road_slope_up400_model_path = L"Data/Model/Road/Road_Slope_Up400.mv1";
	constexpr const wchar_t* road_slope_down400_model_path = L"Data/Model/Road/Road_Slope_Down400.mv1";
	constexpr const wchar_t* rail_slope_up400_model_path = L"Data/Model/Road/Rail_Slope_Up400.mv1";
	constexpr const wchar_t* rail_slope_down400_model_path = L"Data/Model/Road/Rail_Slope_Down400.mv1";
	constexpr const wchar_t* ground_rubble_slope_up400_model_path = L"Data/Model/Road/Ground_Rubble_Slope_Up400.mv1";
	constexpr const wchar_t* ground_rubble_slope_down400_model_path = L"Data/Model/Road/Ground_Rubble_Slope_Down400.mv1";
	constexpr const wchar_t* wall_side_model_path = L"Data/Model/Road/Wall_Side.mv1";
	constexpr const wchar_t* wall_side_slope_model_path = L"Data/Model/Road/Wall_Side_Slope.mv1";
	constexpr const wchar_t* wall_front_model_path = L"Data/Model/Road/Wall_Front.mv1";
	//2ステージ目の帯の上の構造物
	constexpr const wchar_t* overpass_cross_model_path = L"Data/Model/Road/Overpass_Cross.mv1";
	constexpr const wchar_t* overpass_cross_broken_model_path = L"Data/Model/Road/Overpass_Cross_Broken.mv1";
	constexpr const wchar_t* sign_gantry_model_path = L"Data/Model/Road/Sign_Gantry.mv1";
	//2ステージ目の敵
	constexpr const wchar_t* rush_enemy_model_path = L"Data/Model/RushEnemy/RushEnemy.mv1";
	constexpr const wchar_t* turret_enemy_model_path = L"Data/Model/TurretEnemy/TurretEnemy.mv1";
	constexpr const wchar_t* butterfly_enemy_model_path = L"Data/Model/ButterflyEnemy/ButterflyEnemy.mv1";
	//2ステージ目のボスのロケット
	constexpr const wchar_t* rocket_model_path = L"Data/Model/Rocket/Rocket.mv1";

	//---------- 画像のパス ----------
	//プレイヤー
	constexpr const wchar_t* player_normal_map_path = L"Data/Model/Player.fbm/StarSparrow_Normal.png";
	constexpr const wchar_t* player_metalic_map_path = L"Data/Model/Player.fbm/StarSparrow_MetallicSmoothness.png";
	constexpr const wchar_t* player_emission_map_path = L"Data/Model/Player.fbm/StarSparrow_Emission.png";
	//浮遊敵
	constexpr const wchar_t* floating_normal_map_path = L"Data/Model/Drone.fbm/Drone_NormalMap.png";
	constexpr const wchar_t* floating_emission_map_path = L"Data/Model/Drone.fbm/Drone_Emission.png";
	//ワーム
	constexpr const wchar_t* worm_head_normal_map_path = L"Data/Model/Worm_fix.fbm/Worm_Normal.png";
	constexpr const wchar_t* worm_head_metalic_map_path = L"Data/Model/Worm_fix.fbm/Worm_Metallic.png";
	constexpr const wchar_t* worm_head_emission_map_path = L"Data/Model/Worm_fix.fbm/Worm_Emission_Orange.png";
	constexpr const wchar_t* worm_body_diffuse_map_path = L"Data/Model/Worm_fix.fbm/T_Space_Drone_D_Blue.png";
	//突進する敵
	constexpr const wchar_t* rush_enemy_normal_map_path = L"Data/Model/RushEnemy/RushEnemy_Normal.png";
	constexpr const wchar_t* rush_enemy_metalic_map_path = L"Data/Model/RushEnemy/RushEnemy_Metallic.png";
	constexpr const wchar_t* rush_enemy_emission_map_path = L"Data/Model/RushEnemy/RushEnemy_Emission.png";
	//固定砲台の敵
	constexpr const wchar_t* turret_enemy_normal_map_path = L"Data/Model/TurretEnemy/TurretEnemy_Normal.png";
	constexpr const wchar_t* turret_enemy_metalic_map_path = L"Data/Model/TurretEnemy/TurretEnemy_Metallic.png";
	constexpr const wchar_t* turret_enemy_emission_map_path = L"Data/Model/TurretEnemy/TurretEnemy_Emission.png";
	//蝶型の敵
	constexpr const wchar_t* butterfly_enemy_normal_map_path = L"Data/Model/ButterflyEnemy/ButterflyEnemy_Normal.png";
	constexpr const wchar_t* butterfly_enemy_metalic_map_path = L"Data/Model/ButterflyEnemy/ButterflyEnemy_Metallic.png";
	//ロケット
	constexpr const wchar_t* rocket_normal_map_path = L"Data/Model/Rocket/Rocket_Normal.png";
	constexpr const wchar_t* rocket_metalic_map_path = L"Data/Model/Rocket/Rocket_Metallic.png";
	constexpr const wchar_t* rocket_emission_map_path = L"Data/Model/Rocket/Rocket_Emission.png";
	constexpr const wchar_t* butterfly_enemy_emission_map_path = L"Data/Model/ButterflyEnemy/ButterflyEnemy_Emission.png";
	//レティクル
	constexpr const wchar_t* normal_reticle_path = L"Data/Image/NormalReticle.png";
	constexpr const wchar_t* charge_reticle_path = L"Data/Image/ChargeReticle.png";
	//スカイボックス
	constexpr const wchar_t* skybox_front_path = L"Data/Image/SkyBox/skybox_front.png";
	constexpr const wchar_t* skybox_back_path = L"Data/Image/SkyBox/skybox_back.png";
	constexpr const wchar_t* skybox_right_path = L"Data/Image/SkyBox/skybox_right.png";
	constexpr const wchar_t* skybox_left_path = L"Data/Image/SkyBox/skybox_left.png";
	constexpr const wchar_t* skybox_up_path = L"Data/Image/SkyBox/skybox_up.png";
	constexpr const wchar_t* skybox_bottom_path = L"Data/Image/SkyBox/skybox_bottom.png";
	//曇り空のスカイボックス(雨のステージ用)
	constexpr const wchar_t* skybox_cloudy_front_path = L"Data/Image/SkyBoxCloudy/skybox_front.png";
	constexpr const wchar_t* skybox_cloudy_back_path = L"Data/Image/SkyBoxCloudy/skybox_back.png";
	constexpr const wchar_t* skybox_cloudy_right_path = L"Data/Image/SkyBoxCloudy/skybox_right.png";
	constexpr const wchar_t* skybox_cloudy_left_path = L"Data/Image/SkyBoxCloudy/skybox_left.png";
	constexpr const wchar_t* skybox_cloudy_up_path = L"Data/Image/SkyBoxCloudy/skybox_up.png";
	constexpr const wchar_t* skybox_cloudy_bottom_path = L"Data/Image/SkyBoxCloudy/skybox_bottom.png";
	//岩
	constexpr const wchar_t* rock_normal_map_path = L"Data/Model/Rock.fbm/rocks_nm_new.png";
	//タイトル
	constexpr const wchar_t* title_logo_path = L"Data/Image/title_logo.png";
	constexpr const wchar_t* game_start_path = L"Data/Image/SelectFrame/Game_Start.png";
	constexpr const wchar_t* game_end_path = L"Data/Image/SelectFrame/Game_End.png";
	constexpr const wchar_t* game_start_on_cursor_path = L"Data/Image/SelectFrame/Game_Start_OnCursor.png";
	constexpr const wchar_t* game_end_on_cursor_path = L"Data/Image/SelectFrame/Game_End_OnCursor.png";
	constexpr const wchar_t* select_background_path = L"Data/Image/SelectFrame/Select_BackGround.png";
	//ステージセレクト
	constexpr const wchar_t* stage_select_background_path = L"Data/Image/StageSelect/StageSelect_BackGround.png";
	constexpr const wchar_t* stage1_path = L"Data/Image/StageSelect/Stage1.png";
	constexpr const wchar_t* stage1_on_cursor_path = L"Data/Image/StageSelect/Stage1_OnCursor.png";
	constexpr const wchar_t* stage1_preview_path = L"Data/Image/StageSelect/Stage1_Preview.png";
	constexpr const wchar_t* stage2_path = L"Data/Image/StageSelect/Stage2.png";
	constexpr const wchar_t* stage2_on_cursor_path = L"Data/Image/StageSelect/Stage2_OnCursor.png";
	constexpr const wchar_t* stage2_preview_path = L"Data/Image/StageSelect/Stage2_Preview.png";
	constexpr const wchar_t* b_button_path = L"Data/Image/StageSelect/Button_B.png";
	constexpr const wchar_t* back_text_path = L"Data/Image/StageSelect/Back.png";
	constexpr const wchar_t* tutorial_badge_path = L"Data/Image/StageSelect/Tutorial_Badge.png";
	//海
	constexpr const wchar_t* caustics_path = L"Data/Image/Caustics.png";
	//ノイズ
	constexpr const wchar_t* dissolve_noise_path = L"Data/Image/Noise.png";
	//プレイヤーHPゲージ
	constexpr const wchar_t* player_hp_frame_path = L"Data/Image/HPGauge/PlayerHPGauge/HP_Frame_fix.png";
	constexpr const wchar_t* player_hp_gauge_path = L"Data/Image/HPGauge/PlayerHPGauge/HP_Gauge_fix.png";
	//ボス
	constexpr const wchar_t* boss_normal_path = L"Data/Model/Boss.fbm/T_Mech_LOD2_N.png";
	constexpr const wchar_t* boss_emission_path = L"Data/Model/Boss.fbm/T_Mech_LOD2_E.png";
	//頭(顔)を攻撃されたときの、顔だけ赤いエミッションマップ
	constexpr const wchar_t* boss_emission_damage_path = L"Data/Model/Boss.fbm/T_Mech_LOD2_E_Damage.png";
	//2ステージ目のボス
	constexpr const wchar_t* boss2_normal_path = L"Data/Model/Boss2.fbm/Boss2_Normal.png";
	constexpr const wchar_t* boss2_metallic_path = L"Data/Model/Boss2.fbm/Boss2_Metallic.png";
	constexpr const wchar_t* boss2_emission_path = L"Data/Model/Boss2.fbm/Boss2_Emission.png";
	//放熱中(放熱口が黄色く光る)のエミッションマップ
	constexpr const wchar_t* boss2_emission_vent_path = L"Data/Model/Boss2.fbm/Boss2_Emission_Vent.png";
	//弾を受けたとき(ポッドの光る所が全部赤い)のエミッションマップ
	constexpr const wchar_t* boss2_emission_damage_path = L"Data/Model/Boss2.fbm/Boss2_Emission_Damage.png";
	//ボスHPゲージ
	constexpr const wchar_t* boss_hp_frame_path = L"Data/Image/HPGauge/BossHPGauge/Boss_HP_Frame.png";
	constexpr const wchar_t* boss_hp_gauge_path = L"Data/Image/HPGauge/BossHPGauge/Boss_HP_Ber.png";
	//リザルトのテンプレート
	constexpr const wchar_t* result_templete_path = L"Data/Image/Result_Templete.png";
	//Aボタンの画像
	constexpr const wchar_t* a_button_path = L"Data/Image/Button/Button_A.png";
	//決定のテキスト画像
	constexpr const wchar_t* decide_text_path = L"Data/Image/Text/Decide.png";
	//次へのテキスト画像
	constexpr const wchar_t* next_text_path = L"Data/Image/Text/Next.png";
	//リトライ選択肢画像
	constexpr const wchar_t* retry_path = L"Data/Image/SelectFrame/Retry.png";
	//カーソルが乗っているときのリトライ選択肢画像
	constexpr const wchar_t* retry_on_cursor_path = L"Data/Image/SelectFrame/Retry_OnCursor.png";
	//タイトルに戻る選択肢画像
	constexpr const wchar_t* back_title_path = L"Data/Image/SelectFrame/Back_Title.png";
	//カーソルが乗っているときのタイトルに戻る選択肢画像
	constexpr const wchar_t* back_title_on_cursor_path = L"Data/Image/SelectFrame/Back_Title_OnCursor.png";
	//次のステージ選択肢画像
	constexpr const wchar_t* next_stage_path = L"Data/Image/SelectFrame/Next_Stage.png";
	//カーソルが乗っているときの次のステージ選択肢画像
	constexpr const wchar_t* next_stage_on_cursor_path = L"Data/Image/SelectFrame/Next_Stage_OnCursor.png";
	//スペシャルゲージの枠画像
	constexpr const wchar_t* special_gauge_frame_path = L"Data/Image/SpecialGauge/Special_Frame.png";
	//スペシャルゲージの画像
	constexpr const wchar_t* special_gauge_path = L"Data/Image/SpecialGauge/Special_Gauge.png";
	//ゲームに戻る選択肢の画像
	constexpr const wchar_t* back_game_path = L"Data/Image/SelectFrame/Back_Game.png";
	//カーソルが乗っているときのゲームに戻る選択肢の画像
	constexpr const wchar_t* back_game_on_cursor_path = L"Data/Image/SelectFrame/Back_Game_OnCursor.png";
	//ポーズのオプションの選択肢の画像
	constexpr const wchar_t* option_path = L"Data/Image/SelectFrame/Option.png";
	//カーソルが乗っているときのポーズのオプションの選択肢の画像
	constexpr const wchar_t* option_on_cursor_path = L"Data/Image/SelectFrame/Option_OnCursor.png";
	//オプション画面のチャージ:離して撃つの画像
	constexpr const wchar_t* option_release_path = L"Data/Image/SelectFrame/Option_Release.png";
	//カーソルが乗っているときのオプション画面のチャージ:離して撃つの画像
	constexpr const wchar_t* option_release_on_cursor_path = L"Data/Image/SelectFrame/Option_Release_OnCursor.png";
	//オプション画面のチャージ:押し直して撃つの画像
	constexpr const wchar_t* option_press_again_path = L"Data/Image/SelectFrame/Option_PressAgain.png";
	//カーソルが乗っているときのオプション画面のチャージ:押し直して撃つの画像
	constexpr const wchar_t* option_press_again_on_cursor_path = L"Data/Image/SelectFrame/Option_PressAgain_OnCursor.png";
	//オプション画面の効果音の音量の画像
	constexpr const wchar_t* option_se_volume_path = L"Data/Image/SelectFrame/Option_SEVolume.png";
	//カーソルが乗っているときのオプション画面の効果音の音量の画像
	constexpr const wchar_t* option_se_volume_on_cursor_path = L"Data/Image/SelectFrame/Option_SEVolume_OnCursor.png";
	//オプション画面のBGMの音量の画像
	constexpr const wchar_t* option_bgm_volume_path = L"Data/Image/SelectFrame/Option_BGMVolume.png";
	//カーソルが乗っているときのオプション画面のBGMの音量の画像
	constexpr const wchar_t* option_bgm_volume_on_cursor_path = L"Data/Image/SelectFrame/Option_BGMVolume_OnCursor.png";
	//オプション画面のポーズに戻るの画像
	constexpr const wchar_t* option_back_path = L"Data/Image/SelectFrame/Option_Back.png";
	//カーソルが乗っているときのオプション画面のポーズに戻るの画像
	constexpr const wchar_t* option_back_on_cursor_path = L"Data/Image/SelectFrame/Option_Back_OnCursor.png";
	//WARNINGの枠
	constexpr const wchar_t* warning_frame_path = L"Data/Image/Warning/Warning_Frame.png";
	//WARNINGの文字
	constexpr const wchar_t* warning_text_path = L"Data/Image/Warning/Warning_Text.png";
	//WARNINGの下の小さい文字
	constexpr const wchar_t* warning_sub_text_path = L"Data/Image/Warning/Warning_SubText.png";
	//WARNINGの左右のアイコン
	constexpr const wchar_t* warning_icon_path = L"Data/Image/Warning/Warning_Icon.png";
	//WARNING中に画面の縁を赤くする画像
	constexpr const wchar_t* warning_edge_path = L"Data/Image/Warning/Warning_Edge.png";

	//---------- 動画のパス ----------
	//ボス登場ムービー
	constexpr const wchar_t* boss_appear_movie_path = L"Data/Movie/BossAppear.ogv";
	//2ステージ目のボス登場ムービー
	constexpr const wchar_t* boss_appear2_movie_path = L"Data/Movie/BossAppear2.ogv";

	//---------- エフェクトのパス ----------
	constexpr const wchar_t* player_bullet_effect_path = L"Data/Effect/PlayerBullet/PlayerBullet.efk";
	//敵の死亡エフェクト(ワーム・浮遊敵で共通。大きさはスケールで調整)
	constexpr const wchar_t* worm_death_effect_path = L"Data/Effect/EnemyDeath/EnemyDeath.efk";
	constexpr const wchar_t* floating_death_effect_path = L"Data/Effect/EnemyDeath/EnemyDeath.efk";
	constexpr const wchar_t* player_charge_bullet_effect_path = L"Data/Effect/PlayerChargeBullet/PlayerChargeBullet.efk";
	constexpr const wchar_t* charge_explosion_effect_path = L"Data/Effect/ChargeExplosion/ChargeExplosion.efk";
	constexpr const wchar_t* charging_effect_path = L"Data/Effect/Charging/Charging.efk";
	constexpr const wchar_t* enemy_bullet_effect_path = L"Data/Effect/EnemyBullet/EnemyBullet.efk";
	//水しぶき
	constexpr const wchar_t* splash_effect_path = L"Data/Effect/Splash/Splash.efk";
	//浮遊敵召喚
	constexpr const wchar_t* summon_floating_eff_path = L"Data/Effect/SummonFloatingEnemy/SummonFloating.efk";
	//ワーム召喚
	constexpr const wchar_t* summon_worm_eff_path = L"Data/Effect/SummonWormEnemy/SummonWorm.efk";
	//ボスのビーム
	constexpr const wchar_t* boss_beam_eff_patgh = L"Data/Effect/BossBeam/BossBeam_2.efk";
	//2ステージ目のボスの網の予告の線
	constexpr const wchar_t* boss_net_warning_eff_path = L"Data/Effect/BossNet/NetWarning.efk";
	//2ステージ目のボスの網の本番の線
	constexpr const wchar_t* boss_net_laser_eff_path = L"Data/Effect/BossNet/NetLaser.efk";
	//2ステージ目のボスの網の発射口から線の先端へ伸びる光の筋
	constexpr const wchar_t* boss_net_streak_eff_path = L"Data/Effect/BossNet/NetStreak.efk";
	//2ステージ目のボスの扉
	constexpr const wchar_t* boss_shutter_eff_path = L"Data/Effect/BossShutter/Shutter.efk";
	//2ステージ目のボスの扉が閉まりきった瞬間の叩きつけ
	constexpr const wchar_t* boss_shutter_slam_eff_path = L"Data/Effect/BossShutter/ShutterSlam.efk";
	//2ステージ目のボスの放熱中に弱点から出る煙
	constexpr const wchar_t* boss_vent_smoke_eff_path = L"Data/Effect/BossVentSmoke/VentSmoke.efk";
	//2ステージ目のボスの死亡(ジッパーに飲み込まれて閉じる)
	constexpr const wchar_t* boss2_death_eff_path = L"Data/Effect/Boss2Death/Boss2Death.efk";
	//ボスの無敵エフェクト
	constexpr const wchar_t* boss_shield_effect_path = L"Data/Effect/BossShield/BossShield.efk";
	//ヒットエフェクト(敵味方共通)
	constexpr const wchar_t* hit_effect_path = L"Data/Effect/HitEffect/HitEffect.efk";
	//ボスの死亡エフェクト
	constexpr const wchar_t* boss_death_eff_path = L"Data/Effect/BossDeath/BossDeath.efk";
	//ブーストのエフェクト
	constexpr const wchar_t* boost_effect_path = L"Data/Effect/Boost/Boost.efk";
	//羽の水しぶきのエフェクト	
	constexpr const wchar_t* left_wing_splash_effect_path = L"Data/Effect/WingSpray/WingSprayReal_L.efk";//左用
	constexpr const wchar_t* right_wing_splash_effect_path = L"Data/Effect/WingSpray/WingSprayReal_R.efk";//右用
	//バレルロールのエフェクト
	constexpr const wchar_t* left_barrel_roll_effect_path = L"Data/Effect/BarrelRoll/BarrelRoll_v2_R.efk";//左ロール用
	constexpr const wchar_t* right_barrel_roll_effect_path = L"Data/Effect/BarrelRoll/BarrelRoll_v2_L.efk";//右ロール用
	//雨のエフェクト(カメラ追従)
	constexpr const wchar_t* rain_effect_path = L"Data/Effect/Rain/Rain.efk";
	//機体後部の十字の光芒のエフェクト
	constexpr const wchar_t* star_flare_effect_path = L"Data/Effect/StarFlare/StarFlare.efk";

	//---------- CSV上でのモデル識別文字列 ----------
	constexpr const wchar_t* rock1_csv_name = L"Rock1";
	constexpr const wchar_t* rock2_csv_name = L"Rock2";
	constexpr const wchar_t* rock3_csv_name = L"Rock3";
	constexpr const wchar_t* floating_enemy_csv_name = L"FloatingEnemy";
	constexpr const wchar_t* worm_head_csv_name = L"WormHead";
	constexpr const wchar_t* boss_csv_name = L"Boss";
	constexpr const wchar_t* boss2_csv_name = L"Boss2";//2ステージ目のボス
	constexpr const wchar_t* rush_enemy_csv_name = L"RushEnemy";
	constexpr const wchar_t* turret_enemy_csv_name = L"TurretEnemy";
	constexpr const wchar_t* butterfly_enemy_csv_name = L"ButterflyEnemy";
	constexpr const wchar_t* scenery_islanda_csv_name = L"SceneryIslandA";
	constexpr const wchar_t* scenery_islandb_csv_name = L"SceneryIslandB";
	constexpr const wchar_t* scenery_islandc_csv_name = L"SceneryIslandC";
	//2ステージ目のビル(UnityのStageCsvExporterが書き出す名前)
	constexpr const wchar_t* building_tall_broken_csv_name = L"Building_TallBroken";
	constexpr const wchar_t* building_office_gutted_csv_name = L"Building_OfficeGutted";
	constexpr const wchar_t* building_leaning_csv_name = L"Building_Leaning";
	constexpr const wchar_t* building_collapsed_csv_name = L"Building_Collapsed";
	constexpr const wchar_t* building_antenna_tower_csv_name = L"Building_AntennaTower";
	constexpr const wchar_t* building_bridge_wreck_csv_name = L"Building_BridgeWreck";
	//2ステージ目の地面(ビルと同じBuilding.csvに書き出される)
	constexpr const wchar_t* road_straight_csv_name = L"Road_Straight";
	constexpr const wchar_t* road_damaged_csv_name = L"Road_Damaged";
	constexpr const wchar_t* road_debris_csv_name = L"Road_Debris";
	constexpr const wchar_t* rail_straight_csv_name = L"Rail_Straight";
	constexpr const wchar_t* rail_damaged_csv_name = L"Rail_Damaged";
	constexpr const wchar_t* ground_rubble_csv_name = L"Ground_Rubble";
	constexpr const wchar_t* ground_side_right_csv_name = L"Ground_Side_Right";
	constexpr const wchar_t* ground_side_left_csv_name = L"Ground_Side_Left";
	constexpr const wchar_t* road_slope_up400_csv_name = L"Road_Slope_Up400";
	constexpr const wchar_t* road_slope_down400_csv_name = L"Road_Slope_Down400";
	constexpr const wchar_t* rail_slope_up400_csv_name = L"Rail_Slope_Up400";
	constexpr const wchar_t* rail_slope_down400_csv_name = L"Rail_Slope_Down400";
	constexpr const wchar_t* ground_rubble_slope_up400_csv_name = L"Ground_Rubble_Slope_Up400";
	constexpr const wchar_t* ground_rubble_slope_down400_csv_name = L"Ground_Rubble_Slope_Down400";
	constexpr const wchar_t* wall_side_csv_name = L"Wall_Side";
	constexpr const wchar_t* wall_side_slope_csv_name = L"Wall_Side_Slope";
	constexpr const wchar_t* wall_front_csv_name = L"Wall_Front";
	//2ステージ目の帯の上の構造物(これもBuilding.csvに書き出される)
	constexpr const wchar_t* overpass_cross_csv_name = L"Overpass_Cross";
	constexpr const wchar_t* overpass_cross_broken_csv_name = L"Overpass_Cross_Broken";
	constexpr const wchar_t* sign_gantry_csv_name = L"Sign_Gantry";

	//---------- エフェクトの再生スケール ----------
	constexpr float player_bullet_effect_scale = 2.0f;
	constexpr float worm_death_effect_scale = 1.0f;
	constexpr float floating_death_effect_scale = 4.0f;
	constexpr float player_charge_bullet_effect_scale = 1.0f;
	//1.0で外周の半径が400(爆発の判定半径÷400にする)
	constexpr float charge_explosion_effect_scale = 1.75f;
	constexpr float charging_effect_scale = 1.0f;
	constexpr float enemy_bullet_effect_scale = 1.5f;
	constexpr float splash_effect_scale = 3.0f;
	constexpr float summon_floating_eff_scale = 1.0f;
	constexpr float summon_worm_eff_scale = 1.0f;
	constexpr float boss_beam_eff_scale = 2.0f;
	//網のエフェクトは拡大率50で書き出し済みなので読み込み倍率は1.0(動的パラメーターの単位もこの前提)
	constexpr float boss_net_warning_eff_scale = 1.0f;
	constexpr float boss_net_laser_eff_scale = 1.0f;
	constexpr float boss_net_streak_eff_scale = 1.0f;
	//扉のエフェクトも拡大率50で書き出し済みなので読み込み倍率は1.0(幅・高さはゲームの単位のまま渡す)
	constexpr float boss_shutter_eff_scale = 1.0f;
	//叩きつけも扉と同じく拡大率50で書き出し済み
	constexpr float boss_shutter_slam_eff_scale = 1.0f;
	//弱点の煙も拡大率50で書き出し済み
	constexpr float boss_vent_smoke_eff_scale = 1.0f;
	//2ステージ目のボスの死亡も拡大率50で書き出し済み
	constexpr float boss2_death_eff_scale = 1.0f;
	constexpr float boss_shield_eff_scale = 4.0f;
	constexpr float hit_effect_scale = 4.0f;
	constexpr float boss_death_eff_scale = 1.0f;
	constexpr float boost_effect_scale = 1.0f;
	constexpr float left_wing_splash_effect_scale = 1.0f;
	constexpr float right_wing_splash_effect_scale = 1.0f;
	constexpr float left_barrel_roll_effect_scale = 1.0f;
	constexpr float right_barrel_roll_effect_scale = 1.0f;
	//雨はエフェクト側でゲームの大きさに合わせてあるので1.0のまま
	constexpr float rain_effect_scale = 1.0f;
	//十字の光芒もエフェクト側(拡大率50で書き出し)で大きさを合わせてあるので1.0のまま
	constexpr float star_flare_effect_scale = 1.0f;

	//----------フォント系-----------------
	//ファイル場所
	constexpr const wchar_t* result_font_path = L"Data/Fonts/Orbitron-Black.ttf";
	//フォント名
	constexpr const wchar_t* result_font_name = L"Orbitron Black";
	//サイズ
	constexpr int result_font_size = 105;
	//太さ
	constexpr int result_font_thick = 5;
	//フォントタイプ
	constexpr int result_font_type = DX_FONTTYPE_ANTIALIASING_4X4;
	//間隔
	constexpr int font_space = 4;

	//場所
	constexpr const wchar_t* message_font_path = L"Data/Fonts/Makinas-4-Flat.otf";
	//フォント名
	constexpr const wchar_t* message_font_name = L"Makinas-4-Flat";
	//サイズ
	constexpr int message_font_size = 60;
	//太さ
	constexpr int message_font_thick = 3;
	//フォントタイプ
	constexpr int message_font_type = DX_FONTTYPE_ANTIALIASING_4X4;

	//サイズ
	constexpr int task_font_size = 50;
	//太さ
	constexpr int task_font_thick = 3;

	//----------サウンドのパス--------------
	//タイトルでの飛行音
	constexpr const wchar_t* title_boost_sound_path = L"Data/Sounds/Title/TitleBoost.mp3";
	//決定音
	constexpr const wchar_t* decision_sound_path = L"Data/Sounds/Decision.mp3";
	//カーソルが乗った時の音
	constexpr const wchar_t* on_cursor_sound_path = L"Data/Sounds/OnCursor.mp3";
	//タイトルロゴ出現時の衝撃音
	constexpr const wchar_t* title_logo_impact_sound_path = L"Data/Sounds/Title/TitleLogoImpact.mp3";
	//タイトルBGM
	constexpr const wchar_t* title_bgm_sound_path = L"Data/Sounds/Title/TitleBGM.mp3";
	//プレイヤー通常ショット
	constexpr const wchar_t* player_normal_shoot_se_path = L"Data/Sounds/Game/Player/NormalBullet.mp3";
	//プレイヤー死亡
	constexpr const wchar_t* player_death_se_path = L"Data/Sounds/Game/Player/PlayerDeath.mp3";
	//プレイヤーダメージ
	constexpr const wchar_t* player_damage_se_path = L"Data/Sounds/Game/Player/PlayerDamage.mp3";
	//プレイヤーチャージショット
	constexpr const wchar_t* player_charge_shoot_se_path = L"Data/Sounds/Game/Player/ChargeBullet.mp3";
	//ブレーキ
	constexpr const wchar_t* brake_se_path = L"Data/Sounds/Game/Player/Brake.mp3";
	//ブースト
	constexpr const wchar_t* boost_se_path = L"Data/Sounds/Game/Player/Boost.mp3";
	//チャージ中
	constexpr const wchar_t* charging_se_path = L"Data/Sounds/Game/Player/Charging.mp3";
	//チャージ完了
	constexpr const wchar_t* charge_complete_se_path = L"Data/Sounds/Game/Player/ChargeComplete.mp3";
	//宙返り
	constexpr const wchar_t* somersoult_se_path = L"Data/Sounds/Game/Player/Somersoult2.mp3";

	//ボスの着地音
	constexpr const wchar_t* boss_move_se_path = L"Data/Sounds/Game/Boss/BossMove.mp3";
	//ボスのビーム発射音
	constexpr const wchar_t* boss_beam_se_path = L"Data/Sounds/Game/Boss/BossBeam.mp3";
	//ボスの雑魚召喚音
	constexpr const wchar_t* boss_summon_se_path = L"Data/Sounds/Game/Boss/Summon.mp3";
	//ボスの無敵シールド被弾音
	constexpr const wchar_t* boss_recovery_se_path = L"Data/Sounds/Game/Boss/Recovery.mp3";
	//ボスの被弾音
	constexpr const wchar_t* boss_damage_se_path = L"Data/Sounds/Game/Boss/BossDamage.mp3";
	//ボスの死亡音
	constexpr const wchar_t* boss_death_se_path = L"Data/Sounds/Game/Boss/BossDeath.mp3";
	//ボス出現前の地震音
	constexpr const wchar_t* boss_quake_se_path = L"Data/Sounds/Game/Boss/Quake.mp3";

	//浮遊敵・ワームエネミー共通の死亡音(爆発音)
	constexpr const wchar_t* enemy_death_se_path = L"Data/Sounds/Game/EnemyDeath.mp3";
	//浮遊敵・ワームエネミー共通の弾発射音
	constexpr const wchar_t* enemy_shoot_se_path = L"Data/Sounds/Game/EnemyShoot.mp3";
	//浮遊敵がactiveになるときの音
	constexpr const wchar_t* floating_boot_se_path = L"Data/Sounds/Game/Floating/EnemyBoot.mp3";
	//雑魚に弾が当たった(倒していない)時の音
	constexpr const wchar_t* enemy_hit_se_path = L"Data/Sounds/Game/Not_Die_Hit.mp3";

	//チャージショットの爆発音
	constexpr const wchar_t* charge_explosion_se_path = L"Data/Sounds/Game/Player/Charge_Exprosion.mp3";
	//横回転(バレルロール)の音
	constexpr const wchar_t* barrel_roll_se_path = L"Data/Sounds/Game/Player/BarrelRoll.mp3";
	//カウンター成功の音
	constexpr const wchar_t* counter_success_se_path = L"Data/Sounds/Game/Player/Succes_Counter.mp3";
	//カウンター中のスローの音
	constexpr const wchar_t* counter_slow_se_path = L"Data/Sounds/Game/Player/Slow.mp3";
	//ロックオンの音
	constexpr const wchar_t* lock_on_se_path = L"Data/Sounds/Game/Player/Rock_On.mp3";

	//2ステージ目のボスのロケット発射音
	constexpr const wchar_t* gunship_rocket_se_path = L"Data/Sounds/Game/GunshipBoss/Gunship_Boss_Rocket.mp3";
	//2ステージ目のボスの網の音
	constexpr const wchar_t* gunship_net_se_path = L"Data/Sounds/Game/GunshipBoss/Gunship_Boss_Net.mp3";
	//2ステージ目のボスの扉が閉まる音
	constexpr const wchar_t* gunship_shutter_se_path = L"Data/Sounds/Game/GunshipBoss/Gunship_Boss_Shatter.mp3";
	//2ステージ目のボスの扉が閉まりきった時の衝撃音
	constexpr const wchar_t* gunship_shutter_slam_se_path = L"Data/Sounds/Game/GunshipBoss/Shatter_Impact.mp3";
	//2ステージ目のボスの移動音
	constexpr const wchar_t* gunship_move_se_path = L"Data/Sounds/Game/GunshipBoss/Gunship_Boss_Move.mp3";

	//WARNINGの音
	constexpr const wchar_t* warning_se_path = L"Data/Sounds/Game/WARNING.mp3";
	//雨の音(2ステージ目)
	constexpr const wchar_t* rain_se_path = L"Data/Sounds/Game/Rain.mp3";

	//チュートリアルの課題が出た時の音
	constexpr const wchar_t* tutorial_task_appear_se_path = L"Data/Sounds/Game/Tutorial/Tutorial_Pop.mp3";
	//チュートリアルの課題に成功した時の音
	constexpr const wchar_t* tutorial_task_success_se_path = L"Data/Sounds/Game/Tutorial/Tutorial_Success.mp3";
	//チュートリアルのメッセージが出た時の音
	constexpr const wchar_t* tutorial_message_se_path = L"Data/Sounds/Game/Tutorial/Tutorial_Message.mp3";

	//ゲームBGM
	constexpr const wchar_t* game_bgm_path = L"Data/Sounds/Game/GameBGM.mp3";
	//ボスBGM
	constexpr const wchar_t* boss_bgm_path = L"Data/Sounds/Game/Boss1_BGM.mp3";

	//リザルトBGM
	constexpr const wchar_t* result_bgm_path = L"Data/Sounds/Result/ResultBGM.mp3";
	//リザルトのカーテン演出音
	constexpr const wchar_t* data_appear_se_path = L"Data/Sounds/Result/DataAppear.mp3";
	//リザルトのスコア加算音
	constexpr const wchar_t* score_count_se_path = L"Data/Sounds/Result/Score.mp3";
	//ゲームオーバーBGM
	constexpr const wchar_t* gameover_bgm_path = L"Data/Sounds/Result/GameoverBGM.mp3";
}