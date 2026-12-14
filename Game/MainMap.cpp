#include "stdafx.h"
#include "MainMap.h"

MainMap::MainMap()
{
}

bool MainMap::Start()
{
    // マップ読み込み
    //  (前のマップ: "Assets/modelData/map.tkm")
    //  stage.tkm / yatai.tkm は Game/MapGen/gen_stage.py で作った仮モデル
    m_modelRender.Init(
        "Assets/modelData/stage.tkm"
    );

    // ★先にUpdate
    m_modelRender.Update();

    // ★モデルから当たり判定を作る(タイトルの背景の時は作らない)
    if (m_isCollisionEnabled)
    {
        m_physicsStaticObject.CreateFromModel(
            m_modelRender.GetModel(),
            m_modelRender.GetModel().GetWorldMatrix()
        );
    }

    // 屋台(広場の飾り(松・門松・縁台・幟・雪だるま)も入っている)
    m_yataiRender.Init("Assets/modelData/yatai.tkm");
    m_yataiRender.Update();
    if (m_isCollisionEnabled)
    {
        m_yataiPhysics.CreateFromModel(
            m_yataiRender.GetModel(),
            m_yataiRender.GetModel().GetWorldMatrix()
        );
    }

    // 屋台の飾り(カウンターの羽子板・羽根と、店主の後ろの羽根の予備)
    //  45個の羽根・羽子板を1つにまとめたモデル(Game/MapGen/make_yatai_decor.py で作る)
    //  ※1つずつのモデルにすると、描く回数が多すぎて重い(FPSが30に落ちていた)
    //    置き場所を変える時は make_yatai_decor.py をいじって作りなおす
    m_decorRender.Init("Assets/hane_model/yatai_decor.tkm");
    m_decorRender.Update();


    // 広場の後ろの道は張りぼて。入口を見えない壁でふさぐ
    //  (当たり判定を作るためだけにモデルを読む。Render では描かない)
    if (m_isCollisionEnabled)
    {
        m_roadWallModel.Init("Assets/modelData/road_wall.tkm");
        m_roadWallModel.Update();
        m_roadWallPhysics.CreateFromModel(
            m_roadWallModel.GetModel(),
            m_roadWallModel.GetModel().GetWorldMatrix()
        );
    }

    // 雲海(崖下の雲)。当たり判定はなし(弾も凧も通りぬける)
    {
        ModelInitData initData;
        initData.m_tkmFilePath = "Assets/modelData/cloudsea.tkm";
        initData.m_fxFilePath = "Assets/shader/cloudSea.fx";
        initData.m_vsEntryPointFunc = "VSMain";
        initData.m_psEntryPointFunc = "PSMain";
        initData.m_alphaBlendMode = AlphaBlendMode_Trans;   // 半透明
        initData.m_isDepthWrite = false;                    // 後ろの雲や凧が消えないように、深度は書かない
        initData.m_cullMode = D3D12_CULL_MODE_NONE;         // 下からも見えるように
        initData.m_expandConstantBuffer = &m_cloudSeaParam;
        initData.m_expandConstantBufferSize = sizeof(m_cloudSeaParam);
        m_cloudSeaParam.param.Set(0.0f, 0.0f, 0.0f, 0.0f);
        m_cloudSeaParam.cameraPos.Set(0.0f, 0.0f, 0.0f, 1.0f);

        m_cloudSeaRender.SetShadowCasterFlag(false);       // 雲の影は落とさない
        m_cloudSeaRender.InitForwardRendering(initData);
        m_cloudSeaRender.Update();
    }

    return true;
}

MainMap::~MainMap()
{
}

void MainMap::Update()
{
    // 雲海を流す(時間とカメラの位置をシェーダーに送る)
    m_cloudSeaParam.param.x += g_gameTime->GetFrameDeltaTime();
    Vector3 cameraPos = g_camera3D->GetPosition();
    m_cloudSeaParam.cameraPos.Set(cameraPos.x, cameraPos.y, cameraPos.z, 1.0f);

}


void MainMap::Render(RenderContext& rc)
{
    m_modelRender.Draw(rc);
    m_yataiRender.Draw(rc);
    m_decorRender.Draw(rc);
    m_cloudSeaRender.Draw(rc);
}