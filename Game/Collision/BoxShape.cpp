#include <DxLib.h>
#include <algorithm>

#include "BoxShape.h"
#include "SphereShape.h"

BoxShape::BoxShape() :
	ColliderShape(Shape::Box)
{
}

BoxShape::~BoxShape()
{
}

void BoxShape::Update(const Vector3& centerPos,const Vector3& halfSize)
{
	m_centerPos = centerPos;
	m_halfSize = halfSize;
}

void BoxShape::Draw(unsigned int color, bool isFill)
{
#ifdef _DEBUG
	//DrawCube3Dは向かい合う2つの角を指定して軸に沿った箱を書く
	DrawCube3D(
		(m_centerPos - m_halfSize).ToDxLib(),
		(m_centerPos + m_halfSize).ToDxLib(),
		color, color, isFill
	);
#endif
}

bool BoxShape::HitCollision(const SphereShape& sphere) const
{
	//球の中心
	const Vector3 sphereCenter = sphere.GetPos();
	//箱の上下左右前後
	float boxRight 	= m_centerPos.x + m_halfSize.x;
	float boxLeft 	= m_centerPos.x - m_halfSize.x;
	float boxTop 	= m_centerPos.y + m_halfSize.y;
	float boxBottom = m_centerPos.y - m_halfSize.y;
	float boxFront 	= m_centerPos.z + m_halfSize.z;
	float boxBack 	= m_centerPos.z - m_halfSize.z;

	//箱の中で、球から見た一番近い点を求める
	Vector3 closest;
	closest.x = std::clamp(sphereCenter.x, boxLeft, boxRight);
	closest.y = std::clamp(sphereCenter.y, boxBottom, boxTop);
	closest.z = std::clamp(sphereCenter.z, boxBack, boxFront);

	//その点と実際の球の位置の距離が半径以内であれば当たっている
	float dist = (sphereCenter - closest).Length();
	return dist <= sphere.GetRadius();
}
