#include "stdafx.h"
#include "Loading.h"
#include "Game.h"

namespace
{
    const char* BACKGROUND_TEXTURE = "Assets/sprite/white.DDS";

    // 背景の色(R, G, B) 濃い紺色
    const Vector3 BACKGROUND_COLOR(0.04f, 0.07f, 0.16f);

    // Gameを作ってから、何フレーム待ってから消し始めるか
    // (Gameを作った次のフレームでマップやプレイヤー、その次で空や凧を読み込むため)
    const int WAIT_FRAMES_AFTER_CREATE = 4;

    // フェードアウトにかける時間(秒)
    const float FADE_TIME = 0.4f;

    // 1フレームの時間。読み込み中は1フレームが数秒になるので、固定の値を使う
    const float DELTA_TIME = 1.0f / 60.0f;

    // 文字の位置は「左上」の座標。幅はフォントの文字幅から計算した値
    //  (画面の中心が 0,0。右と上がプラス)
    void SetupFont(FontRender& font, const wchar_t* text, float widthAt1x, float y, float scale)
    {
        font.SetText(text);
        font.SetScale(scale);
        font.SetPosition(Vector3(-widthAt1x * scale * 0.5f, y, 0.0f));
    }
}

bool Loading::Start()
{
    // 背景(白い画像を画面全体に広げて、色を付ける)
    m_background.Init(BACKGROUND_TEXTURE, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT);
    m_background.SetPivot(Vector2(0.5f, 0.5f));
    m_background.SetPosition(Vector3::Zero);

    // 読み込み中は画面が止まるので、点を動かすアニメーションはしない
    SetupFont(m_titleFont, L"NOW LOADING...", 308.0f, 140.0f, 2.0f);

    SetupFont(m_messageFont, L"凧（たこ）を撃ち落とそう！", 572.0f, 20.0f, 1.0f);
    SetupFont(m_guideHeadFont, L"- 操作方法 -", 264.0f, -90.0f, 0.9f);
    SetupFont(m_guideFont1, L"移動：W A S D　　視点：マウス　　射撃：左クリック", 1078.0f, -150.0f, 0.8f);
    SetupFont(m_guideFont2, L"ジャンプ：スペース　　ダッシュ：左Shift　　設定：Esc", 1144.0f, -200.0f, 0.8f);

    ApplyAlpha(1.0f);
    m_background.Update();

    return true;
}

void Loading::Update()
{
    m_frame++;

    // ---- ロード画面が1回表示されてから、Gameを作る ----
    if (m_isGameCreated == false)
    {
        if (m_frame >= 2)
        {
            NewGO<Game>(0, "game");
            m_isGameCreated = true;
        }
        return;
    }

    // ---- 読み込みが終わるまで待って、フェードアウト ----
    m_framesAfterCreate++;
    if (m_framesAfterCreate < WAIT_FRAMES_AFTER_CREATE)
    {
        return;
    }

    m_alpha -= DELTA_TIME / FADE_TIME;
    if (m_alpha <= 0.0f)
    {
        DeleteGO(this);
        return;
    }
    ApplyAlpha(m_alpha);
}

void Loading::ApplyAlpha(float alpha)
{
    m_background.SetMulColor(Vector4(BACKGROUND_COLOR.x, BACKGROUND_COLOR.y, BACKGROUND_COLOR.z, alpha));
    m_background.Update();

    // 文字は色に透明度を掛けておく(文字の描画は色と透明度を掛け合わせた値を使うため)
    Vector4 white(alpha, alpha, alpha, alpha);
    Vector4 yellow(1.0f * alpha, 0.85f * alpha, 0.3f * alpha, alpha);
    Vector4 gray(0.75f * alpha, 0.8f * alpha, 0.9f * alpha, alpha);

    m_titleFont.SetColor(white);
    m_messageFont.SetColor(yellow);
    m_guideHeadFont.SetColor(gray);
    m_guideFont1.SetColor(gray);
    m_guideFont2.SetColor(gray);
}

void Loading::Render(RenderContext& rc)
{
    m_background.Draw(rc);
    m_titleFont.Draw(rc);
    m_messageFont.Draw(rc);
    m_guideHeadFont.Draw(rc);
    m_guideFont1.Draw(rc);
    m_guideFont2.Draw(rc);
}
