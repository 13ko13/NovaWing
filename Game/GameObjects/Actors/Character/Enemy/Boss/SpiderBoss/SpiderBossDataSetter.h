#pragma once
#include <vector>
#include <memory>
#include <string>

class SpiderBoss;
struct GameContext;
class SpiderBossDataSetter
{
public:
    //敵を生成
    static std::shared_ptr<SpiderBoss> CreateEnemy(
        const GameContext& context,//GameSceneから借りるもの
        const std::wstring& csvFolderName
    );
};

