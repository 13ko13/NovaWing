#pragma once
#include <memory>

class Player;
class CameraBase;
class BulletManager;
class SoundManager;
class EffectManager;
class OutlineRenderer;

/// <summary>
/// ゲームシーンが持っていて、キャラクターたちが借りるものをまとめたもの
/// 持ち主はGameSceneなので、借りる側はweak_ptrで持つ
/// </summary>
struct GameContext
{
	std::weak_ptr<Player> pPlayer;//プレイヤー
	std::weak_ptr<CameraBase> pCamera;//カメラ
	std::weak_ptr<BulletManager> pBulletManager;//弾の管理
	std::weak_ptr<SoundManager> pSoundManager;//音の管理
	std::weak_ptr<EffectManager> pEffectManager;//エフェクトの管理
	std::weak_ptr<OutlineRenderer> pOutlineRenderer;//アウトラインを描く担当
};
