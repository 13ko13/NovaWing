#pragma once
#include <memory>
#include <vector>
#include <string>

class EnemyBase;
struct GameContext;
class FloatingEnemyDataSetter
{
public:
	//敵を生成
	static std::vector<std::shared_ptr<EnemyBase>> CreateEnemy(
		const GameContext& context,//GameSceneから借りるもの
		float offsetZ,
		const std::wstring& csvFolderName);

private:

};

