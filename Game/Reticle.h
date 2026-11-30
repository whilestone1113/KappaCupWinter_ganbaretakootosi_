#pragma once

//#include "SpriteRender.h"

#include "k2EnginePreCompile.h"

class Reticle : public IGameObject
{
public:
    Reticle();
    ~Reticle();

    void Update();
    void Render(RenderContext& rc);

private:
    // レティクルのスプライト
    SpriteRender m_spriteRender;
};