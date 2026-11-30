#include "stdafx.h"
#include "MainMap.h"
#include "Game.h"
#include "Player.h"

MainMap::MainMap()
{



    // マップ読み込み
    //  (前のマップ: "Assets/modelData/map.tkm")
    //  stage.tkm / yatai.tkm は Game/MapGen/gen_stage.py で作った仮モデル
    m_modelRender.Init(
        "Assets/modelData/stage.tkm"
    );

    // ★先にUpdate
    m_modelRender.Update();

    // ★モデルから当たり判定を作る
    m_physicsStaticObject.CreateFromModel(
        m_modelRender.GetModel(),
        m_modelRender.GetModel().GetWorldMatrix()
    );

    // 屋台
    m_yataiRender.Init("Assets/modelData/yatai.tkm");
    m_yataiRender.Update();
    m_yataiPhysics.CreateFromModel(
        m_yataiRender.GetModel(),
        m_yataiRender.GetModel().GetWorldMatrix()
    );



    // 当たり判定確認
   /* PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();*/


}


MainMap::~MainMap()
{

}

void MainMap::Update()
{

}


void MainMap::Render(RenderContext& rc)
{
    m_modelRender.Draw(rc);
    m_yataiRender.Draw(rc);
}