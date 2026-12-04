#include "stdafx.h"
#include "ControlHint.h"

namespace
{
    const wchar_t* HEAD_TEXT = L"操作方法";

    const wchar_t* LINE_TEXTS[] = {
        L"移動：W A S D　　視点：マウス",
        L"射撃：左クリック　　ねらう：右クリック",
        L"ジャンプ：スペース　　ダッシュ：左Shift",
        L"設定：Esc",
    };

    // 文字の大きさ(大きさ1の時)。全角1文字 ≒ 44
    const float FONT_HEIGHT = 44.0f;

    const float HEAD_SCALE_RATE = 1.15f;   // 見出しは説明より少し大きく
    const float LINE_GAP_RATE = 1.2f;      // 行の間かく(文字の高さの何倍か)

    // 色(見出しは金色、説明は白っぽい色。ふちどりは黒)
    const Vector4 HEAD_COLOR(1.0f, 0.82f, 0.4f, 1.0f);
    const Vector4 LINE_COLOR(0.96f, 0.93f, 0.86f, 1.0f);
    const Vector4 EDGE_COLOR(0.0f, 0.0f, 0.0f, 1.0f);
    const float   EDGE_SIZE = 2.0f;

    // 文字の色に透明度を掛ける(文字の描画は色と透明度を掛け合わせた値を使うため)
    Vector4 Premultiply(const Vector4& color, float alpha)
    {
        float a = color.w * alpha;
        return Vector4(color.x * a, color.y * a, color.z * a, a);
    }
}

void ControlHint::Init(float left, float top, float scale)
{
    const float headScale = scale * HEAD_SCALE_RATE;
    m_headFont.SetText(HEAD_TEXT);
    m_headFont.SetScale(headScale);
    m_headFont.SetPosition(Vector3(left, top, 0.0f));

    float y = top - FONT_HEIGHT * headScale * LINE_GAP_RATE;
    for (int i = 0; i < LINE_NUM; i++)
    {
        m_lineFonts[i].SetText(LINE_TEXTS[i]);
        m_lineFonts[i].SetScale(scale);
        m_lineFonts[i].SetPosition(Vector3(left, y, 0.0f));
        y -= FONT_HEIGHT * scale * LINE_GAP_RATE;
    }

    SetAlpha(1.0f);
}

void ControlHint::SetAlpha(float alpha)
{
    m_headFont.SetColor(Premultiply(HEAD_COLOR, alpha));
    m_headFont.SetShadowParam(true, EDGE_SIZE, Premultiply(EDGE_COLOR, alpha));
    for (FontRender& font : m_lineFonts)
    {
        font.SetColor(Premultiply(LINE_COLOR, alpha));
        font.SetShadowParam(true, EDGE_SIZE, Premultiply(EDGE_COLOR, alpha));
    }
}

void ControlHint::Draw(RenderContext& rc)
{
    m_headFont.Draw(rc);
    for (FontRender& font : m_lineFonts)
    {
        font.Draw(rc);
    }
}
