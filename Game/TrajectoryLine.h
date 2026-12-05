#pragma once

#include "k2EnginePreCompile.h"
#include "Ball.h"

// 弾がどこに飛ぶかを点線(予測線)で表示する
//  ・Ballと同じ計算で、弾の通り道を先に計算する
//  ・地面や壁に当たる所で線を止めて、着弾マークを出す
//  ・凧に当たる時は、線を赤くする
//  ・手前の凧の後ろに隠れている所は、線を灰色にする
class TrajectoryLine : public IGameObject
{
public:
    TrajectoryLine();
    ~TrajectoryLine();

    void Update();
    void Render(RenderContext& rc);

private:
    // 何フレーム分ごとに点を置くか(小さいほど点が細かくなる)
    static constexpr int DOT_STEP = 2;

    // 弾が消えるまでのフレーム数(+ 少し余分)
    static constexpr int MAX_STEPS = (int)(Ball::LIFE_TIME / Ball::DELTA_TIME) + 2;

    // 点の最大数(弾が消えるまでのフレーム数 ÷ DOT_STEP)
    static constexpr int MAX_DOTS = MAX_STEPS / DOT_STEP + 2;

    // 地面や壁との当たり(重いレイ判定)を、何フレーム分まとめて1本の線で調べるか
    static constexpr int RAY_CHUNK = 4;

    // ワールド座標の点を画面に置く。画面の後ろならfalse
    bool PlaceSprite(SpriteRender& sprite, const Vector3& worldPos, float baseScale);

private:
    SpriteRender m_dots[MAX_DOTS];  // 線の点
    SpriteRender m_endMark;         // 着弾マーク
    int  m_dotCount = 0;            // 今表示している点の数
    bool m_showEndMark = false;     // 着弾マークを表示するか
};
