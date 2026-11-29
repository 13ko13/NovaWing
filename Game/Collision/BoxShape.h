#pragma once
#include "Game/Collision/ColliderShape.h"
#include "Utility/Vector3.h"

class SphereShape;
class BoxShape : public ColliderShape
{
public:
	BoxShape();
	virtual ~BoxShape();

	//更新処理
	void Update(const Vector3& centerPos,const Vector3& halfSize);
	//描画
	void Draw(unsigned int color, bool isFill = false) override;
	//球との判定
	bool HitCollision(const SphereShape& sphere) const;

private:
	//箱の中心位置
	Vector3 m_centerPos;
	//箱の中心から端までの長さ
	Vector3 m_halfSize;
};
