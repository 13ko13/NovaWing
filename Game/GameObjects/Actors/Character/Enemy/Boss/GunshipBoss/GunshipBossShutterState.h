#pragma once
#include "Game/GameObjects/Actors/Character/Enemy/Boss/GunshipBoss/IGunshipBossState.h"
#include "Utility/Vector3.h"

class BoxShape;
class GunshipBoss;
class GunshipBossShutterState : public IGunshipBossState
{
public:
	GunshipBossShutterState(std::weak_ptr<GunshipBoss> pBoss);
	virtual ~GunshipBossShutterState();

	//初期化処理
	void Enter() override;
	//更新処理
	void Update() override;
	//終了処理
	void Exit() override;
	//描画処理
	void Draw() override;

	//扉攻撃の当たり判定が有効かを返す
	bool IsShutterHitActive() const;
	//扉攻撃の判定で使用するBoxを返す
	const std::shared_ptr<BoxShape>& GetShutterBox() const { return m_shutterBox; }

private:
	//攻撃の段階
	enum class ShutterPhase
	{
		Wait,//待機
		Shake,//予備動作
		Close,//閉じる
		Closed,//閉じた後
		FadeOut,//消える
	};

	//現在の段階
	ShutterPhase m_phase;
	//扉の段階を変更する
	void ChangePhase(ShutterPhase nextPhase);

	//段階ごとの更新処理
	void UpdateWait();//待機
	void UpdateShake();//予備動作
	void UpdateClose();//閉じる
	void UpdateClosed();//閉じた後
	void UpdateFadeOut();//消える

private:
	//扉攻撃の当たり判定に使用する箱
	std::shared_ptr<BoxShape> m_shutterBox;

	//時間
	int m_frame = 0;
	//扉の位置の中心
	Vector3 m_shutterPos;
};
