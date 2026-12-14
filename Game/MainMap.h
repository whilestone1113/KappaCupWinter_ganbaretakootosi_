#pragma once

#include "gameObject/IGameObject.h"

class MainMap : public IGameObject
{
public:

    MainMap();
    ~MainMap();

    // 読み込みは Start で行う(NewGO の直後に SetCollisionEnabled を呼べるように)
    bool Start();
    void Update();
    // 当たり判定を作るか(初期値 true)。タイトルの背景では歩かないので false にして軽くする
    //  ※ NewGO の直後(Start の前)に呼ぶ
    void SetCollisionEnabled(bool enabled) { m_isCollisionEnabled = enabled; }
    void Render(RenderContext& rc);

private:

    // 地形(崖上の広場 + 崖 + 谷 + 周りの山)  ※Game/MapGen/gen_stage.py で生成
    ModelRender m_modelRender;
    PhysicsStaticObject m_physicsStaticObject;

    // 屋台(真ん中がプレイヤーの「凧落とし」屋)
    ModelRender m_yataiRender;
    PhysicsStaticObject m_yataiPhysics;

    // 屋台の飾り(カウンターの羽子板・羽根と、店主の後ろの羽根の予備。当たり判定はなし)
    //  羽根・羽子板を置き場所に並べて1つにまとめたモデル(Game/MapGen/make_yatai_decor.py)
    //  台・おぼん・木箱・得点表は yatai.tkm の中(gen_stage.py)
    ModelRender m_decorRender;

    bool m_isCollisionEnabled = true;

    // 広場の後ろの道の入口をふさぐ見えない壁(当たり判定だけ。描かない)
    ModelRender m_roadWallModel;
    PhysicsStaticObject m_roadWallPhysics;

    // 雲海(崖下の雲)  ※板は Game/MapGen/gen_cloudsea.py、模様は Assets/shader/cloudSea.fx
    //  シェーダーに送る値(cloudSea.fx の CloudSeaCb と同じならび)
    struct CloudSeaParam
    {
        Vector4 param;       // x = 時間(秒)
        Vector4 cameraPos;   // xyz = カメラの位置
    };
    ModelRender   m_cloudSeaRender;
    CloudSeaParam m_cloudSeaParam;


};