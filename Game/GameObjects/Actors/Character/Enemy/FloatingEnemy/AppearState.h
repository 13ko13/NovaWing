#pragma once
#include "IFloatingEnemyState.h"
#include "Utility/Vector3.h"
class AppearState : public IFloatingEnemyState
{
public:
	AppearState(std::weak_ptr<FloatingEnemy> pEnemy);
	~AppearState();

	void Enter() override;//ステートに入った時
	void Update() override;//更新処理
	void Exit() override;//ステートから出たとき

private:
	//画面の外から入り始める
	//入ってくる方向と、画面に映らなくなる距離を決めて、そこに置く
	void StartEntering();

private:
	//最後に止まる位置(配置された位置)
	Vector3 m_targetPos;
	//画面の外側への方向
	Vector3 m_outwardDir;
	//止まる位置からどれだけ外側から入ってくるか
	float m_enterDistance = 0.0f;
	//画面の外から入ってきている途中か
	bool m_isEntering = false;
	//入り始めてからのフレーム
	float m_frame = 0.0f;
};

