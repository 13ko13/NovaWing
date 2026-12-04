#include "BossBase.h"

BossBase::BossBase(BossBaseData& data) :
	EnemyBase(data.modelID, data.context)
{
}

BossBase::~BossBase()
{
}
