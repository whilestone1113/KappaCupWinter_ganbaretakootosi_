#include "stdafx.h"
#include "Loading.h"
#include "Game.h"
#include "GameSettings.h"
#include "Input.h"
#include "sound/SoundSource.h"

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

    // スタート案内の点滅の速さ(1秒に何回点滅するか)
    const float BLINK_SPEED = 1.2f;

    // ---- カウントダウン(3・2・1・スタート！) ----
    const wchar_t* COUNT_TEXTS[] = { L"3", L"2", L"1", L"スタート！" };
    const int   COUNT_NUM = 4;
    const int   COUNT_START_INDEX = 3;       // 「スタート！」の番号。ここでゲームが動き出す
    const float COUNT_INTERVAL = 1.0f;       // 1つの数字を出しておく時間(秒)
    const float COUNT_START_TIME = 0.9f;     // 「スタート！」を出しておく時間(秒)
    const float COUNT_POP_TIME = 0.15f;      // 大きい所から、元の大きさになるまでの時間
    const float COUNT_POP_SCALE = 2.5f;      // 出始めの大きさ(元の何倍か)
    const float COUNT_FADE_TIME = 0.25f;     // 消える時にかける時間(最後のこの時間で消える)
    const float COUNT_NUMBER_SCALE = 4.0f;   // 数字の大きさ
    const float COUNT_START_SCALE = 2.5f;    // 「スタート！」の大きさ
    const float COUNT_Y = 40.0f;             // 文字の真ん中の高さ(画面の真ん中が0)

    // 文字の大きさ(大きさ1の時)。半角1文字 ≒ 22、全角1文字 ≒ 44、高さ ≒ 44
    const float HALF_WIDTH_CHAR = 22.0f;
    const float FULL_WIDTH_CHAR = 44.0f;
    const float FONT_HALF_HEIGHT = 22.0f;

    // 色(墨のふちどり。数字は白、「スタート！」は朱色)
    const Vector4 COUNT_NUMBER_COLOR(1.0f, 0.97f, 0.9f, 1.0f);
    const Vector4 COUNT_START_COLOR(0.85f, 0.18f, 0.12f, 1.0f);
    const Vector4 COUNT_EDGE_COLOR(0.07f, 0.07f, 0.09f, 1.0f);
    const float   COUNT_EDGE_SIZE = 3.0f;

    // 数字が出た時の音(Title.cpp で登録している番号)
    const int COUNT_SOUND_ID = 10;

    // 文字の幅(大きさ1の時)をだいたいで計算する
    float EstimateWidth(const wchar_t* text)
    {
        float width = 0.0f;
        for (const wchar_t* c = text; *c != L'\0'; c++)
        {
            width += (*c < 0x100) ? HALF_WIDTH_CHAR : FULL_WIDTH_CHAR;
        }
        return width;
    }

    // 文字の色に透明度を掛ける(文字の描画は色と透明度を掛け合わせた値を使うため)
    Vector4 Premultiply(const Vector4& color, float alpha)
    {
        float a = color.w * alpha;
        return Vector4(color.x * a, color.y * a, color.z * a, a);
    }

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

Loading::~Loading()
{
    // 途中で消された時も、ゲームが止まったままにならないようにする
    GameSettings::SetWaitingStart(false);
}

bool Loading::Start()
{
    // 読み込み中〜スタートが押されるまで、ゲームを止める
    GameSettings::SetWaitingStart(true);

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

    // カウントダウンの文字(筆文字)
    m_countFont.SetFontType(enFontType_Brush);

    // スタート案内(読み込みが終わるまでは描かない)
    SetupFont(m_startFont, L"PRESS A BUTTON / CLICK でスタート", 704.0f, -270.0f, 1.0f);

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

    // ---- 読み込みが終わるまで待つ ----
    if (m_isReady == false)
    {
        m_framesAfterCreate++;
        if (m_framesAfterCreate >= WAIT_FRAMES_AFTER_CREATE)
        {
            // 読み込み完了。スタート待ちにする
            m_isReady = true;
            SetupFont(m_titleFont, L"READY!", 132.0f, 140.0f, 2.0f);
            ApplyAlpha(1.0f);
        }
        return;
    }

    // ---- スタートが押されるまで待つ ----
    if (m_isStarted == false)
    {
        // スタート案内を点滅させる
        m_blinkTimer += DELTA_TIME;
        float blink = 0.6f + 0.4f * cosf(m_blinkTimer * BLINK_SPEED * 6.2832f);
        m_startFont.SetColor(Vector4(1.0f * blink, 0.85f * blink, 0.3f * blink, blink));

        if (g_pad[0]->IsTrigger(enButtonA) || GameInput::IsDecideTrigger())
        {
            // ロード画面を消して、カウントダウンへ(まだゲームは止めたまま)
            m_isStarted = true;
        }
        return;
    }

    // ---- フェードアウト ----
    if (m_isCountdown == false)
    {
        m_alpha -= DELTA_TIME / FADE_TIME;
        if (m_alpha <= 0.0f)
        {
            m_alpha = 0.0f;
            m_isCountdown = true;
            SetCountText(0);
        }
        ApplyAlpha(m_alpha);
        return;
    }

    // ---- 3・2・1・スタート！ ----
    UpdateCountdown();
}

void Loading::SetCountText(int index)
{
    m_countIndex = index;
    m_countTimer = 0.0f;
    m_countFont.SetText(COUNT_TEXTS[index]);
    m_countHalfWidth = EstimateWidth(COUNT_TEXTS[index]) * 0.5f;

    // 「スタート！」が出たら、ゲームが動き出す
    if (index == COUNT_START_INDEX)
    {
        GameSettings::SetWaitingStart(false);
    }

    // ドン!の音
    SoundSource* se = NewGO<SoundSource>(0);
    se->Init(COUNT_SOUND_ID);
    se->SetVolume(GameSettings::GetSeVolume() * (index == COUNT_START_INDEX ? 1.0f : 0.7f));
    se->Play(false);
}

void Loading::UpdateCountdown()
{
    m_countTimer += DELTA_TIME;

    const bool isStartText = (m_countIndex == COUNT_START_INDEX);
    const float showTime = isStartText ? COUNT_START_TIME : COUNT_INTERVAL;

    // 時間が来たら、次の文字へ。「スタート！」が終わったらロード画面ごと消す
    if (m_countTimer >= showTime)
    {
        if (m_countIndex + 1 >= COUNT_NUM)
        {
            DeleteGO(this);
            return;
        }
        SetCountText(m_countIndex + 1);
    }

    // 大きい所からドン!と小さくなって、最後にすっと消える
    float p = m_countTimer / COUNT_POP_TIME;
    if (p > 1.0f) { p = 1.0f; }
    float ease = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);   // 最初は速く、最後はゆっくり
    float rate = COUNT_POP_SCALE + (1.0f - COUNT_POP_SCALE) * ease;

    float alpha = p;
    float fadeStart = showTime - COUNT_FADE_TIME;
    if (m_countTimer > fadeStart)
    {
        alpha = 1.0f - (m_countTimer - fadeStart) / COUNT_FADE_TIME;
        if (alpha < 0.0f) { alpha = 0.0f; }
    }

    const Vector4& color = isStartText ? COUNT_START_COLOR : COUNT_NUMBER_COLOR;
    const float scale = isStartText ? COUNT_START_SCALE : COUNT_NUMBER_SCALE;

    m_countFont.SetScale(scale * rate);
    m_countFont.SetColor(Premultiply(color, alpha));
    m_countFont.SetShadowParam(true, COUNT_EDGE_SIZE, Premultiply(COUNT_EDGE_COLOR, alpha));
    // 拡大の中心を文字の真ん中にするので、位置は画面の真ん中(x = 0)でよい
    //  (エンジンの中で y は「1 - y」にされ、単位はピクセルなので、こう渡す)
    m_countFont.SetPivot(m_countHalfWidth, 1.0f - FONT_HALF_HEIGHT);
    m_countFont.SetPosition(Vector3(0.0f, COUNT_Y, 0.0f));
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
    m_startFont.SetColor(yellow);
}

void Loading::Render(RenderContext& rc)
{
    // カウントダウン中は、カウントダウンの文字だけ
    if (m_isCountdown)
    {
        m_countFont.Draw(rc);
        return;
    }

    m_background.Draw(rc);
    m_titleFont.Draw(rc);
    m_messageFont.Draw(rc);
    m_guideHeadFont.Draw(rc);
    m_guideFont1.Draw(rc);
    m_guideFont2.Draw(rc);

    // スタート案内は、読み込みが終わってから出す
    if (m_isReady)
    {
        m_startFont.Draw(rc);
    }
}
