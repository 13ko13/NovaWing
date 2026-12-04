#pragma once
#include <vector>
#include <memory>
#include <string>

class GunshipBoss;
struct GameContext;
class GunshipBossDataSetter
{
public:
    //敵を生成
    static std::shared_ptr<GunshipBoss> CreateEnemy(
        const GameContext& context,//GameSceneから借りるもの
        const std::wstring& csvFolderName
    );
};
