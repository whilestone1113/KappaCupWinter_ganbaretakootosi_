#pragma once

#include "k2EnginePreCompile.h"
#include "Ball.h"

class Player;

// 弾がどこに飛ぶかを点線(予測線)で表示する
//  ・Ballと同じ計算で、弾の通り道を先に計算する
//  ・地面や壁に当たる所で線を止めて、着弾マークを出す
//  ・凧に当たる時は、そこで線を止めて、着弾マークを出す(色は変えない)
//  ・手前の凧の後ろに隠れている所は、線を灰色にする
class TrajectoryLine : public IGameObject
{
public:
    TrajectoryLine();
    ~TrajectoryLine();

    void Update();
    void Render(RenderContext& rc);

    // start → end の間に地面や壁があるか調べる(弾がすり抜ける物は無視する)
    //  当たったら hitPos に当たった所を入れて true。即着弾の能力(Player)でも使う
    static bool RayTestStage(const Vector3& start, const Vector3& end, Vector3& hitPos);

private:
    // 何フレーム分ごとに点を置くか(小さいほど点が細かくなる)
    static constexpr int DOT_STEP = 2;

    // 弾が消えるまでのフレーム数(+ 少し余分)
    static constexpr int MAX_STEPS = (int)(Ball::LIFE_TIME / Ball::DELTA_TIME) + 2;

    // 点の最大数(弾が消えるまでのフレーム数 ÷ DOT_STEP)
    static constexpr int MAX_DOTS = MAX_STEPS / DOT_STEP + 2;

    // 地面や壁との当たり(重いレイ判定)を、何フレーム分まとめて1本の線で調べるか
    static constexpr int RAY_CHUNK = 4;

    // 即着弾の能力の時の予測線(当たる所の印だけ)
    void UpdateHitscanLine(Player* player);
    // 散弾の能力の時の、羽根が広がる向きの印
    void UpdateSpreadMarks(Player* player);

    // ワールド座標の点を画面に置く。画面の後ろならfalse
    bool PlaceSprite(SpriteRender& sprite, const Vector3& worldPos, float baseScale);

private:
    SpriteRender m_dots[MAX_DOTS];  // 線の点
    SpriteRender m_endMark;         // 着弾マーク
    int  m_dotCount = 0;            // 今表示している点の数
    bool m_showEndMark = false;     // 着弾マークを表示するか

    // 散弾の広がりの印(まわりの4つの羽根の向き)
    static constexpr int SPREAD_MARK_NUM = 4;
    SpriteRender m_spreadMarks[SPREAD_MARK_NUM];
    bool m_showSpreadMarks = false;
};
