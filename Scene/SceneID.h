#pragma once

enum class SceneID : int
{
	None,//シーンが何もない状態(起動直後など)
	Title,//タイトル
	StageSelect,//ステージセレクト
	Game,//ゲーム
	Pause,//ポーズ
	Option,//オプション(ポーズの上に重ねる)
	Gameover,//ゲームオーバー
	Clear,//クリア
	Loading,//ロード中
};
