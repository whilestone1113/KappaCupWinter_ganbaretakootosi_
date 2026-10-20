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

    ModelRender m_modelRender;
    PhysicsStaticObject m_physicsStaticObject;


};