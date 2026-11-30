#pragma once
#include "IGunshipBossState.h"

class GunshipBoss;
class GunshipBossFormChangeState : public IGunshipBossState
{
public:
	GunshipBossFormChangeState(const std::weak_ptr<GunshipBoss> pBoss);
	virtual ~GunshipBossFormChangeState();

	//初期化処理
	void Enter() override;
	//更新処理
	void Update() override;
	//終了処理
	void Exit() override;
	//描画処理
	void Draw() override;
};
