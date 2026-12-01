#include "stdafx.h"
#include "Result.h"
#include "Title.h"
#include "Game.h"
#include "Enemy.h"
#include "Input.h"
#include "sound/SoundSource.h"
#include "GameSettings.h"

namespace
{
    // 文字の大きさ(大きさ1の時)。半角1文字 ≒ 22、全角1文字 ≒ 44、高さ ≒ 44
    //  (筆文字フォントは、全角 = 1マス・半角 = 半マスにそろえて作ってある)
    const float HALF_WIDTH_CHAR = 22.0f;
    const float FULL_WIDTH_CHAR = 44.0f;
    const float FONT_HALF_HEIGHT = 22.0f;

    // ---- 画像 ----
    const char* HANSHI_TEXTURE = "Assets/sprite/hanshi.DDS";   // 半紙(SpriteGen/make_hanshi.py で作る)
    const char* WHITE_TEXTURE = "Assets/sprite/white.DDS";     // ハンコのわく用

    // ---- 色 ----
    const Vector4 INK_COLOR(0.07f, 0.07f, 0.09f, 1.0f);        // 墨
    const Vector4 SHU_COLOR(0.78f, 0.16f, 0.10f, 1.0f);        // 朱(ボス撃破)
    const Vector4 GUIDE_COLOR(0.30f, 0.30f, 0.32f, 1.0f);

    // ---- 出てくるタイミング(秒) ----
    const float FIRST_DELAY = 0.5f;        // 画面に来てから、最初の行が出るまで
    const float LINE_INTERVAL = 0.4f;      // 1行ごとの間隔
    const float SCORE_EXTRA_DELAY = 0.5f;  // 合計の得点の前は、少しためる
    const float STAMP_DELAY = 1.0f;        // 合計の得点が出てから、ハンコまで
    const float GUIDE_DELAY = 1.0f;        // ハンコから、案内まで

    // ---- ドン!の動き ----
    const float POP_TIME = 0.15f;          // 大きい所から、元の大きさになるまでの時間
    const float POP_START_SCALE = 2.2f;    // 出始めの大きさ(元の何倍か)
    const float STAMP_POP_TIME = 0.18f;
    const float STAMP_START_SCALE = 3.5f;  // ハンコは、もっと大きい所から押される
    const float SHAKE_TIME = 0.35f;        // ハンコを押した時に画面がゆれる時間
    const float SHAKE_POWER = 14.0f;       // ゆれの大きさ
    const float SCORE_SHAKE_POWER = 5.0f;  // 合計の得点が出た時のゆれ

    // ---- ハンコのわく ----
    const float STAMP_FRAME_PAD_X = 30.0f;     // 文字とわくのすき間(横)
    const float STAMP_FRAME_PAD_Y = 26.0f;     // 文字とわくのすき間(縦)
    const float STAMP_FRAME_THICK = 14.0f;     // わくの太さ

    // ドン!の音(登録した番号。Title.cpp で登録している)
    //  ★専用の音を作ったら、Title.cpp で登録して、この番号を変える
    const int DON_SOUND_ID = 10;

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

    // 文字の色に、すける量をかける
    //  文字の描画は「色 × すけない量」をかけた色を使う決まり(premultiplied alpha)なので、
    //  a だけ下げると、色がうすくならずに明るく(白っぽく)なってしまう
    Vector4 Premultiply(const Vector4& color, float alpha)
    {
        float a = color.w * alpha;
        return Vector4(color.x * a, color.y * a, color.z * a, a);
    }

    float Clamp01(float value)
    {
        if (value < 0.0f) { return 0.0f; }
        if (value > 1.0f) { return 1.0f; }
        return value;
    }
}

void Result::SetupText(PopText& pop, const wchar_t* text, float x, float y, float scale,
    const Vector4& color, bool left)
{
    pop.font.SetFontType(enFontType_Brush);   // 筆文字
    pop.font.SetText(text);
    pop.halfWidth = EstimateWidth(text) * 0.5f;
    pop.scale = scale;
    pop.color = color;
    // 大きくなったり小さくなったりする時に、文字の真ん中を中心にしたいので、中心の位置で持っておく
    pop.center.x = left ? (x + pop.halfWidth * scale) : x;
    pop.center.y = y;
}

float Result::UpdatePop(PopText& pop, float popTime, float startScale, const Vector2& shake)
{
    float t = m_timer - pop.appearTime;
    float p = Clamp01(t / popTime);
    float ease = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);   // 最初は速く、最後はゆっくり

    float rate = startScale + (1.0f - startScale) * ease;
    Vector4 color = Premultiply(pop.color, p);   // だんだん見えてくる

    pop.font.SetScale(pop.scale * rate);
    pop.font.SetColor(color);
    pop.font.SetRotation(pop.rotation);
    pop.font.SetPosition(Vector3(pop.center.x + shake.x, pop.center.y + shake.y, 0.0f));
    // 回転・拡大の中心を、文字の真ん中にする
    //  (エンジンの中で y は「1 - y」にされ、単位はピクセルなので、こう渡す)
    pop.font.SetPivot(pop.halfWidth, 1.0f - FONT_HALF_HEIGHT);
    return rate;
}

void Result::UpdateStampFrame(float scaleRate, float alpha, const Vector2& shake)
{
    // 文字の回転(画面で時計回りが+)と、スプライトの回転(反時計回りが+)は向きが逆
    const float angle = -m_stamp.rotation;
    const float c = cosf(angle);
    const float s = sinf(angle);

    Quaternion rot;
    rot.SetRotationDegZ(angle * 180.0f / 3.14159265f);

    // 上・下・左・右の線の、ハンコの真ん中からの位置
    const Vector2 offsets[4] = {
        Vector2(0.0f,  m_stampFrameHalf.y),
        Vector2(0.0f, -m_stampFrameHalf.y),
        Vector2(-m_stampFrameHalf.x, 0.0f),
        Vector2( m_stampFrameHalf.x, 0.0f),
    };

    Vector4 color = m_stamp.color;
    color.w *= alpha;

    for (int i = 0; i < 4; i++)
    {
        float ox = offsets[i].x * scaleRate;
        float oy = offsets[i].y * scaleRate;
        Vector3 pos(
            m_stamp.center.x + shake.x + ox * c - oy * s,
            m_stamp.center.y + shake.y + ox * s + oy * c,
            0.0f);
        m_stampFrame[i].SetPosition(pos);
        m_stampFrame[i].SetRotation(rot);
        m_stampFrame[i].SetScale(Vector3(scaleRate, scaleRate, 1.0f));
        m_stampFrame[i].SetMulColor(color);
        m_stampFrame[i].Update();
    }
}

void Result::PlayDonSound(float volume)
{
    SoundSource* se = NewGO<SoundSource>(0);
    se->Init(DON_SOUND_ID);
    se->SetVolume(GameSettings::GetSeVolume() * volume);
    se->Play(false);
}

bool Result::Start()
{
    // ---- 背景(半紙)。画面いっぱいに広げる ----
    m_background.Init(HANSHI_TEXTURE, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT);
    m_background.SetPosition(Vector3::Zero);
    m_background.Update();

    wchar_t text[64];

    // ---- 上から順番に並べる ----
    SetupText(m_pops[enPopTitle], L"結果", 0.0f, 360.0f, 3.1f, INK_COLOR, false);

    // 種類ごとの内訳
    //  例) ノーマル　 3体 x 100点 =   300点
    //  名前は全角4文字にそろえる(タンクは3文字なので全角スペースを足す)
    const float lineScale = 1.15f;
    const float lineX = -340.0f;
    const float lineTopY = 240.0f;
    const float lineStepY = 62.0f;
    for (int i = 0; i < TYPE_NUM; i++)
    {
        Enemy::EnemyType type = (Enemy::EnemyType)i;
        const wchar_t* name = Enemy::GetTypeName(type);
        const wchar_t* pad = (wcslen(name) < 4) ? L"　" : L"";
        int count = Enemy::GetDefeatedCount(type);
        int point = Enemy::GetPoint(type);
        swprintf_s(text, L"%ls%ls　%2d体 x %3d点 = %5d点", name, pad, count, point, count * point);
        SetupText(m_pops[enPopLine0 + i], text, lineX, lineTopY - lineStepY * (float)i, lineScale, INK_COLOR, true);
    }

    // ボス
    const float bossY = lineTopY - lineStepY * (float)TYPE_NUM;
    if (Enemy::IsBossDefeated())
    {
        swprintf_s(text, L"ボス　　　 撃破!       = %5d点", Enemy::GetPoint(Enemy::enBoss));
        SetupText(m_pops[enPopBoss], text, lineX, bossY, lineScale, SHU_COLOR, true);
    }
    else
    {
        swprintf_s(text, L"ボス　　　 にげられた  = %5d点", 0);
        SetupText(m_pops[enPopBoss], text, lineX, bossY, lineScale, INK_COLOR, true);
    }

    // 合計の撃破数
    swprintf_s(text, L"撃破数　%d体", Enemy::GetDefeatedCount());
    SetupText(m_pops[enPopDefeat], text, 0.0f, -75.0f, 1.55f, INK_COLOR, false);

    // 合計の得点(一番下に大きく)
    //  右にハンコが押されるので、少し左に寄せる(5けたでもハンコと重ならない位置)
    int score = Enemy::GetScore();
    swprintf_s(text, L"得点　%d点", score);
    SetupText(m_pops[enPopScore], text, -90.0f, -195.0f, 2.7f, INK_COLOR, false);

    // ---- 出てくる時間を決める ----
    float time = FIRST_DELAY;
    for (int i = 0; i < enPopNum; i++)
    {
        if (i == enPopScore)
        {
            time += SCORE_EXTRA_DELAY;
        }
        m_pops[i].appearTime = time;
        time += LINE_INTERVAL;
    }

    // ---- ハンコ ----
    //  クリア: 朱色で大きい「合格」 / クリアできなかった: 藍色で小さめの「不合格」
    m_isClear = (score >= GameSettings::GetClearScore());   // かんたん 1700点 / 難しい 2500点
    if (m_isClear)
    {
        SetupText(m_stamp, L"合格", 640.0f, -170.0f, 4.3f, Vector4(0.86f, 0.08f, 0.06f, 0.88f), false);
        m_stampEdgeColor = Vector4(0.62f, 0.02f, 0.02f, 0.88f);
    }
    else
    {
        SetupText(m_stamp, L"不合格", 640.0f, -170.0f, 2.9f, Vector4(0.20f, 0.30f, 0.62f, 0.82f), false);
        m_stampEdgeColor = Vector4(0.10f, 0.16f, 0.42f, 0.82f);
    }
    m_stamp.rotation = -0.25f;   // ななめに押したように
    m_stampTime = m_pops[enPopScore].appearTime + STAMP_DELAY;
    m_stamp.appearTime = m_stampTime;

    // ハンコのわく(文字のまわりの四角)
    m_stampFrameHalf.x = m_stamp.halfWidth * m_stamp.scale + STAMP_FRAME_PAD_X;
    m_stampFrameHalf.y = FONT_HALF_HEIGHT * m_stamp.scale + STAMP_FRAME_PAD_Y;
    const float frameW = m_stampFrameHalf.x * 2.0f + STAMP_FRAME_THICK;
    const float frameH = m_stampFrameHalf.y * 2.0f + STAMP_FRAME_THICK;
    m_stampFrame[0].Init(WHITE_TEXTURE, frameW, STAMP_FRAME_THICK);   // 上
    m_stampFrame[1].Init(WHITE_TEXTURE, frameW, STAMP_FRAME_THICK);   // 下
    m_stampFrame[2].Init(WHITE_TEXTURE, STAMP_FRAME_THICK, frameH);   // 左
    m_stampFrame[3].Init(WHITE_TEXTURE, STAMP_FRAME_THICK, frameH);   // 右

    // ---- 案内 ----
    SetupText(m_guide, L"Aボタン / クリックで タイトルへ", 0.0f, -380.0f, 1.05f, GUIDE_COLOR, false);
    m_guideTime = m_stampTime + STAMP_POP_TIME + GUIDE_DELAY;
    m_guide.appearTime = m_guideTime;

    return true;
}

void Result::Update()
{
    float deltaTime = g_gameTime->GetFrameDeltaTime();
    if (deltaTime > 0.1f)
    {
        deltaTime = 0.1f;
    }

    bool isInput = (g_pad[0]->IsTrigger(enButtonA) || GameInput::IsDecideTrigger());

    if (m_timer < m_guideTime)
    {
        // 射撃で連打していたAボタン(クリック)で、すぐ飛ばないように、1秒は受け付けない
        //  1秒たった後に押したら、演出を飛ばして全部出す
        if (m_timer >= 1.0f && isInput)
        {
            m_timer = m_guideTime;
            m_nextSoundIndex = enPopNum;   // 飛ばした分の音は鳴らさない
            m_isStampSoundPlayed = true;
            isInput = false;               // 同じ押した瞬間で、タイトルへ行かないように
        }
        else
        {
            m_timer += deltaTime;
        }
    }
    else
    {
        m_timer += deltaTime;
        if (isInput)
        {
            NewGO<Title>(0, "title");   // タイトルへ
            DeleteGO(this);
            return;
        }
    }

    // ---- ドン!の音(文字が元の大きさになった瞬間に鳴らす) ----
    while (m_nextSoundIndex < enPopNum
        && m_timer >= m_pops[m_nextSoundIndex].appearTime + POP_TIME)
    {
        PlayDonSound(m_nextSoundIndex == enPopScore ? 1.0f : 0.6f);
        m_nextSoundIndex++;
    }
    if (m_isStampSoundPlayed == false && m_timer >= m_stampTime + STAMP_POP_TIME)
    {
        PlayDonSound(1.0f);
        m_isStampSoundPlayed = true;
    }

    // ---- ゆれ ----
    Vector2 shake(0.0f, 0.0f);
    {
        float power = 0.0f;
        float t = 0.0f;
        float stampHit = m_stampTime + STAMP_POP_TIME;
        float scoreHit = m_pops[enPopScore].appearTime + POP_TIME;
        if (m_timer >= stampHit && m_timer < stampHit + SHAKE_TIME)
        {
            t = m_timer - stampHit;
            power = SHAKE_POWER * (m_isClear ? 1.0f : 0.6f);
        }
        else if (m_timer >= scoreHit && m_timer < scoreHit + SHAKE_TIME)
        {
            t = m_timer - scoreHit;
            power = SCORE_SHAKE_POWER;
        }
        if (power > 0.0f)
        {
            float k = 1.0f - t / SHAKE_TIME;   // だんだん小さく
            shake.x = sinf(t * 90.0f) * power * k;
            shake.y = cosf(t * 70.0f) * power * k;
        }
    }

    // 半紙もいっしょにゆらす(机をドン!とたたいた感じ)
    m_background.SetPosition(Vector3(shake.x, shake.y, 0.0f));
    m_background.Update();

    // ---- 文字の大きさ・色・位置 ----
    for (int i = 0; i < enPopNum; i++)
    {
        UpdatePop(m_pops[i], POP_TIME, POP_START_SCALE, shake);
    }

    // ハンコ(文字・ふち・わく)
    {
        float rate = UpdatePop(m_stamp, STAMP_POP_TIME, STAMP_START_SCALE, shake);
        float p = Clamp01((m_timer - m_stampTime) / STAMP_POP_TIME);
        m_stamp.font.SetShadowParam(true, 3.0f, Premultiply(m_stampEdgeColor, p));
        UpdateStampFrame(rate, p, shake);
    }

    // 案内は、ふわっと出て点滅する
    UpdatePop(m_guide, 0.3f, 1.0f, Vector2(0.0f, 0.0f));
    if (m_timer >= m_guideTime + 0.3f)
    {
        float blink = 0.6f + 0.4f * sinf((m_timer - m_guideTime) * 4.0f);
        m_guide.font.SetColor(Premultiply(m_guide.color, blink));
    }
}

void Result::Render(RenderContext& rc)
{
    // 一番うしろに半紙
    m_background.Draw(rc);

    // 出てくる時間になったものだけ描く
    for (auto& pop : m_pops)
    {
        if (m_timer >= pop.appearTime)
        {
            pop.font.Draw(rc);
        }
    }
    if (m_timer >= m_stamp.appearTime)
    {
        for (auto& frame : m_stampFrame)
        {
            frame.Draw(rc);
        }
        m_stamp.font.Draw(rc);
    }
    if (m_timer >= m_guide.appearTime)
    {
        m_guide.font.Draw(rc);
    }
}
