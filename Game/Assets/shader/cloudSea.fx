// 雲海(崖下の雲)のシェーダー
//  ・板(Game/MapGen/gen_cloudsea.py で作る)に、もくもくした雲の模様を描く
//  ・模様はノイズで作るので、画像はいらない。時間で少しずつ流れる
//  ・半透明(アルファブレンド)。板を何枚か重ねて、雲に厚みを出している

///////////////////////////////////////
// 構造体
///////////////////////////////////////
struct SPSIn
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float3 biNormal : BINORMAL;
    float2 uv : TEXCOORD0;
    float3 worldPos : TEXCOORD1;
};

// ゲームから送る値(MainMap.cpp の CloudSeaParam と同じならび)
cbuffer CloudSeaCb : register(b1)
{
    float4 g_param;      // x = 時間(秒)
    float4 g_cameraPos;  // xyz = カメラの位置
};

#include "ModelVSCommon.h"

///////////////////////////////////////
// 雲の見た目の調整
///////////////////////////////////////
static const float CLOUD_BASE_Y = -1500.0f;     // 一番下の板の高さ(gen_cloudsea.py と合わせる)
static const float CLOUD_TOP_Y = -1200.0f;      // 一番上の板の高さ
static const float CLOUD_SIZE = 2200.0f;        // 大きな雲のかたまりの大きさ
static const float CLOUD_DETAIL_SIZE = 650.0f;  // 細かいもくもくの大きさ
static const float CLOUD_SPEED = 0.012f;        // 流れる速さ
static const float CLOUD_ALPHA = 0.80f;         // 1枚の板の濃さ(重なるともっと濃くなる)
static const float FADE_START = 9000.0f;        // カメラからこの距離より遠いと、だんだん消える
static const float FADE_END = 12000.0f;
static const float3 CLOUD_LIGHT = float3(1.00f, 1.00f, 1.00f);   // 日が当たっている所の色
static const float3 CLOUD_SHADE = float3(0.66f, 0.71f, 0.82f);   // かげの色(少し青い)
static const float BRIGHTNESS = 0.95f;                           // 全体の明るさ

///////////////////////////////////////
// ノイズ(なめらかな乱数)
///////////////////////////////////////
float Hash(float2 p)
{
    p = frac(p * float2(123.34f, 456.21f));
    p += dot(p, p + 45.32f);
    return frac(p.x * p.y);
}

float Noise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    float a = Hash(i);
    float b = Hash(i + float2(1.0f, 0.0f));
    float c = Hash(i + float2(0.0f, 1.0f));
    float d = Hash(i + float2(1.0f, 1.0f));
    float2 u = f * f * (3.0f - 2.0f * f);
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

// 大きさのちがうノイズを重ねて、雲らしいもくもくにする
float Fbm(float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    [unroll]
    for (int i = 0; i < 5; i++)
    {
        v += a * Noise(p);
        p = p * 2.03f + float2(17.1f, 9.7f);
        a *= 0.5f;
    }
    return v;
}

///////////////////////////////////////
// 頂点シェーダー
///////////////////////////////////////
SPSIn VSMainCore(SVSIn vsIn, float4x4 mWorldLocal, uniform bool isUsePreComputedVertexBuffer)
{
    SPSIn psIn;
    psIn.pos = CalcVertexPositionInWorldSpace(vsIn.pos, mWorldLocal, isUsePreComputedVertexBuffer);
    psIn.worldPos = (float3)psIn.pos;
    psIn.pos = mul(mView, psIn.pos);
    psIn.pos = mul(mProj, psIn.pos);
    psIn.normal = float3(0.0f, 1.0f, 0.0f);
    psIn.tangent = float3(1.0f, 0.0f, 0.0f);
    psIn.biNormal = float3(0.0f, 0.0f, 1.0f);
    psIn.uv = vsIn.uv;
    return psIn;
}

///////////////////////////////////////
// ピクセルシェーダー
///////////////////////////////////////
float4 PSMain(SPSIn psIn) : SV_Target0
{
    float3 wp = psIn.worldPos;
    float t = g_param.x;

    // 何枚目の板か(0.0 = 一番下、1.0 = 一番上)
    float layer = saturate((wp.y - CLOUD_BASE_Y) / (CLOUD_TOP_Y - CLOUD_BASE_Y));

    // 大きなかたまり + 細かいもくもく。板ごとに模様と流れる速さを少しずらす
    float2 flow = float2(1.0f, 0.4f) * t * CLOUD_SPEED * (1.0f + layer * 0.5f);
    float big = Fbm(wp.xz / CLOUD_SIZE + flow + layer * 3.7f);
    float detail = Fbm(wp.xz / CLOUD_DETAIL_SIZE - flow * 1.7f + layer * 5.1f);
    float d = big * 0.75f + detail * 0.25f;

    // 上の板ほど雲がまばら(雲の上のほうがぽこぽこして見える)
    float threshold = lerp(0.20f, 0.42f, layer);   // 小さいほど雲が多い
    float density = smoothstep(threshold, threshold + 0.25f, d);

    float alpha = density * CLOUD_ALPHA;

    // 遠い所はだんだん消す(板の端が見えないように)
    float dist = length(wp.xz - g_cameraPos.xz);
    alpha *= 1.0f - smoothstep(FADE_START, FADE_END, dist);

    // 上の板・濃い所ほど明るく、下の板・うすい所は少し青いかげの色
    float light = saturate(layer * 0.6f + density * 0.5f);
    float3 color = lerp(CLOUD_SHADE, CLOUD_LIGHT, light) * BRIGHTNESS;

    return float4(color, alpha);
}
