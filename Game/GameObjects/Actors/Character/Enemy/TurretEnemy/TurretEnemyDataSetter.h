#pragma once
#include <memory>
#include <vector>
#include <string>

class EnemyBase;
struct GameContext;
/// <summary>
/// 固定砲台の敵をCSVから作成するクラス
/// </summary>
class TurretEnemyDataSetter
{
public:
	//敵を生成
	static std::vector<std::shared_ptr<EnemyBase>> CreateEnemy(
		const GameContext& context,//GameSceneから借りるもの
		float offsetZ,
		const std::wstring& csvFolderName);

private:

protected:
};
