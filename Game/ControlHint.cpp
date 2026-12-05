#include "stdafx.h"
#include "ControlHint.h"

namespace
{
    const wchar_t* HEAD_TEXT = L"操作方法";

    // 上の2行(ICON_LINE_NUM)は「移動」アイコンの右に並べる(移動のなかま)
    const wchar_t* LINE_TEXTS[] = {
        L"W A S D",
        L"ダッシュ：左Shift",
        L"視点：マウス　　設定：Esc",
        L"射撃：左クリック　　ねらう：右クリック",
    };

    // 文字の大きさ(大きさ1の時)。全角1文字 ≒ 44
    const float FONT_HEIGHT = 44.0f;

    // 「移動」アイコン
    const char* MOVE_ICON_TEXTURE = "Assets/sprite/icon_move.DDS";
    const float ICON_EXTRA_RATE = 0.15f;   // 2行分の高さより、どれだけ大きくするか(文字の高さの何倍か)
    const float ICON_GAP_RATE = 0.25f;     // アイコンと文字のすき間(文字の高さの何倍か)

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
    const float lineStep = FONT_HEIGHT * scale * LINE_GAP_RATE;   // 1行ごとに下がる量

    // 「移動」アイコン: 上の2行の高さに合わせた正方形(文字の上はしから、2行目の文字の下はしまで)
    const float iconSize = lineStep * (ICON_LINE_NUM - 1) + FONT_HEIGHT * scale * (1.0f + ICON_EXTRA_RATE);
    const float iconCenterY = y - (lineStep * (ICON_LINE_NUM - 1) + FONT_HEIGHT * scale) * 0.5f;
    m_moveIcon.Init(MOVE_ICON_TEXTURE, iconSize, iconSize);
    m_moveIcon.SetPivot(Vector2(0.5f, 0.5f));
    m_moveIcon.SetPosition(Vector3(left + iconSize * 0.5f, iconCenterY, 0.0f));
    m_moveIcon.Update();
    const float iconTextLeft = left + iconSize + FONT_HEIGHT * scale * ICON_GAP_RATE;   // アイコンの右の文字の左はし

    for (int i = 0; i < LINE_NUM; i++)
    {
        m_lineFonts[i].SetText(LINE_TEXTS[i]);
        m_lineFonts[i].SetScale(scale);
        float x = (i < ICON_LINE_NUM) ? iconTextLeft : left;
        m_lineFonts[i].SetPosition(Vector3(x, y, 0.0f));
        y -= lineStep;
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
    // アイコン(画像の色はそのまま、透明度だけ変える)
    m_moveIcon.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
    m_moveIcon.Update();
}

void ControlHint::Draw(RenderContext& rc)
{
    m_headFont.Draw(rc);
    m_moveIcon.Draw(rc);
    for (FontRender& font : m_lineFonts)
    {
        font.Draw(rc);
    }
}
