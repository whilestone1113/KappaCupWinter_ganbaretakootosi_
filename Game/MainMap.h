#pragma once

#include "gameObject/IGameObject.h"

class Enemy;

class MainMap : public IGameObject
{
public:

    MainMap();
    ~MainMap();

    void Update();
    void Render(RenderContext& rc);

private:

    // 地形(崖上の広場 + 崖 + 谷 + 周りの山)  ※Game/MapGen/gen_stage.py で生成
    ModelRender m_modelRender;
    PhysicsStaticObject m_physicsStaticObject;

    // 屋台(真ん中がプレイヤーの「凧落とし」屋)
    ModelRender m_yataiRender;
    PhysicsStaticObject m_yataiPhysics;


};