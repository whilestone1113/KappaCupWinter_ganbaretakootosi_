#include "stdafx.h"
#include "Reticle.h"

Reticle::Reticle()
{
    // レティクル画像の読み込み
    m_spriteRender.Init(
        "Assets/hane_model/kurosuhea.DDS",
        200.0f,
        150.0f
    );

    // 画面中央に配置
    m_spriteRender.SetPosition({ 0.0f, 0.0f, 0.0f });

    // 画像の中心を基準にする
    m_spriteRender.SetPivot(Vector2(0.5f, 0.5f));
}

Reticle::~Reticle()
{

}

void Reticle::Update()
{
    m_spriteRender.Update();
}

void Reticle::Render(RenderContext& rc)
{
    m_spriteRender.Draw(rc);
}