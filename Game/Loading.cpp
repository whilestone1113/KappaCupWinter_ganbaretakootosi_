#include "stdafx.h"
#include "Loading.h"
#include "ControlHint.h"
#include "Game.h"
#include "Title.h"
#include "Shopkeeper.h"
#include "GameSettings.h"
#include "Input.h"
#include "sound/SoundSource.h"

namespace
{
    // 背景の画像(凧の種類の紹介。元は「ロード画面 1920×1080@2x.png」)
    const char* BACKGROUND_TEXTURE = "Assets/sprite/loading.DDS";
    const char* BACKGROUND_WHITE = "Assets/sprite/white.DDS";   // ゲージ用

    // ---- 画像のカードの下の、空いている所に並べる ----
    //  カードの左はし・右はしに合わせる(画面の真ん中が 0,0。右と上がプラス)
    const float AREA_LEFT = -870.0f;
    const float AREA_RIGHT = 870.0f;

    // 左下: 操作説明のヒント
    const float HINT_TOP = -335.0f;      // 見出しの上はし
    const float HINT_SCALE = 0.7f;

    // 右下: NOW LOADING... / READY! と、ローディングのゲージ
    const float STATUS_Y = -350.0f;      // 文字の上はし
    const float STATUS_SCALE = 1.1f;
    const float GAUGE_WIDTH = 560.0f;    // ゲージの長さ
    const float GAUGE_HEIGHT = 16.0f;    // ゲージの太さ
    const float GAUGE_EDGE = 3.0f;       // ふちの太さ
    const float GAUGE_Y = -425.0f;       // ゲージの真ん中の高さ

    // ゲージの色(ふちはカードのわくと同じ金色、中身は朱色)
    const Vector3 GAUGE_EDGE_COLOR(0.85f, 0.65f, 0.25f);
    const Vector3 GAUGE_BACK_COLOR(0.05f, 0.07f, 0.14f);
    const Vector3 GAUGE_FILL_COLOR(0.82f, 0.2f, 0.15f);

    // ゲージが目標に近づく速さ(1フレームで残りの何割進むか)
    const float GAUGE_FOLLOW = 0.25f;

    // ---- スタート案内(ロード画面が消えた後、ゲーム画面の上に出す) ----
    const wchar_t* START_TEXT = L"PRESS A BUTTON / CLICK でスタート";
    const float START_Y = -150.0f;       // 文字の上はし(真ん中の照準より下)
    const float START_SCALE = 1.2f;
    const Vector4 START_COLOR(1.0f, 0.85f, 0.3f, 1.0f);
    const Vector4 START_EDGE_COLOR(0.0f, 0.0f, 0.0f, 1.0f);
    const float   START_EDGE_SIZE = 3.0f;

    // Gameの読み込みが終わってから、何フレーム待ってから消し始めるか
    // (最後に作ったもの(空など)の Start と、最初の描画が終わるのを待つ)
    const int WAIT_FRAMES_AFTER_LOADED = 3;

    // 明るさの自動調整(明暗順応)を、すぐに今の画面に合わせ続ける時間(秒)
    //  ロード画面が出ている間は毎フレーム呼んで、裏の 3D 画面の明るさにすぐ合わせておく
    //  (合わせないと、真っ暗だった時の明るさのまま、ゲーム画面が白飛びして見える)
    const float ADAPT_INSTANT_TIME = 0.5f;

    // フェードアウトにかける時間(秒)
    const float FADE_TIME = 0.4f;

    // スタート案内の点滅の速さ(1秒に何回点滅するか)
    const float BLINK_SPEED = 1.2f;

    // ---- カウントダウン(3・2・1・スタート！) ----
    const wchar_t* COUNT_TEXTS[] = { L"3", L"2", L"1", L"スタート！" };
    const int   COUNT_NUM = 4;
    const int   COUNT_START_INDEX = 3;       // 「スタート！」の番号。ここでゲームが動き出す
    const float COUNT_INTERVAL = 0.7f;       // 1つの数字を出しておく時間(秒)(前は 1.0)
    const float COUNT_START_TIME = 0.7f;     // 「スタート！」を出しておく時間(秒)(前は 0.9)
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
    // 「スタート！」の時の、合図の鈴の音(Title.cpp で登録している番号)
    const int START_BELL_SOUND_ID = 20;
    const float START_BELL_VOLUME = 1.0f;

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

    // 文字を右そろえで置く(right = 右はしの x、top = 上はしの y)
    //  (画面の中心が 0,0。右と上がプラス。文字の位置は「左上」の座標)
    void SetupFontRight(FontRender& font, const wchar_t* text, float right, float top, float scale)
    {
        font.SetText(text);
        font.SetScale(scale);
        font.SetPosition(Vector3(right - EstimateWidth(text) * scale, top, 0.0f));
    }

    // 白い画像を広げて、色を付けた四角にする
    void SetupBar(SpriteRender& sprite, float width, float height, const Vector2& pivot, const Vector3& pos)
    {
        sprite.Init(BACKGROUND_WHITE, width, height);
        sprite.SetPivot(pivot);
        sprite.SetPosition(pos);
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

    // 背景(画像を画面全体に広げる)
    m_background.Init(BACKGROUND_TEXTURE, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT);
    m_background.SetPivot(Vector2(0.5f, 0.5f));
    m_background.SetPosition(Vector3::Zero);

    // 右下: 読み込み中の文字とゲージ
    //  (読み込み中は画面が止まるので、点を動かすアニメーションはしない)
    SetupFontRight(m_titleFont, L"NOW LOADING...", AREA_RIGHT, STATUS_Y, STATUS_SCALE);

    const float gaugeLeft = AREA_RIGHT - GAUGE_WIDTH;
    const float gaugeCenterX = AREA_RIGHT - GAUGE_WIDTH * 0.5f;
    SetupBar(m_gaugeFrame, GAUGE_WIDTH + GAUGE_EDGE * 2.0f, GAUGE_HEIGHT + GAUGE_EDGE * 2.0f,
        Vector2(0.5f, 0.5f), Vector3(gaugeCenterX, GAUGE_Y, 0.0f));
    SetupBar(m_gaugeBack, GAUGE_WIDTH, GAUGE_HEIGHT,
        Vector2(0.5f, 0.5f), Vector3(gaugeCenterX, GAUGE_Y, 0.0f));
    // 中身は左はしを基準にして、横の大きさで長さを変える
    SetupBar(m_gaugeFill, GAUGE_WIDTH, GAUGE_HEIGHT,
        Vector2(0.0f, 0.5f), Vector3(gaugeLeft, GAUGE_Y, 0.0f));
    UpdateGauge();

    // 左下: 操作説明のヒント
    m_hint.Init(AREA_LEFT, HINT_TOP, HINT_SCALE);

    // カウントダウンの文字(筆文字)
    m_countFont.SetFontType(enFontType_Brush);

    // スタート案内(ロード画面が消えてから、ゲーム画面の真ん中に出す)
    m_startFont.SetText(START_TEXT);
    m_startFont.SetScale(START_SCALE);
    m_startFont.SetPosition(Vector3(-EstimateWidth(START_TEXT) * START_SCALE * 0.5f, START_Y, 0.0f));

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
            m_game = NewGO<Game>(0, "game");
            m_isGameCreated = true;
        }
        return;
    }

    // ---- 読み込みが終わるまで待つ ----
    //  Game は何フレームかに分けて読み込む(Game::GetLoadProgress で進み具合が分かる)
    if (m_isReady == false)
    {
        // ロード画面の裏の 3D 画面に、明るさをすぐ合わせ続ける(白飛び対策)
        g_renderingEngine->NotifyChangeScene(ADAPT_INSTANT_TIME);

        const bool isLoaded = (m_game != nullptr && m_game->IsLoaded());
        if (isLoaded && m_framesAfterCreate < WAIT_FRAMES_AFTER_LOADED)
        {
            m_framesAfterCreate++;
        }

        // ゲージは、読み込みの進み具合に向かって伸ばす(最後の待ちの分も少し入れる)
        float target = (m_game != nullptr) ? m_game->GetLoadProgress() * 0.9f : 0.0f;
        target += 0.1f * (float)m_framesAfterCreate / (float)WAIT_FRAMES_AFTER_LOADED;
        m_gaugeRate += (target - m_gaugeRate) * GAUGE_FOLLOW;
        if (fabsf(target - m_gaugeRate) < 0.005f)
        {
            m_gaugeRate = target;
        }
        UpdateGauge();

        // ゲージが満タンになったら、読み込み完了。ロード画面を消し始める
        if (m_framesAfterCreate >= WAIT_FRAMES_AFTER_LOADED && m_gaugeRate >= 1.0f)
        {
            m_isReady = true;
            SetupFontRight(m_titleFont, L"READY!", AREA_RIGHT, STATUS_Y, STATUS_SCALE);
            ApplyAlpha(1.0f);
        }
        return;
    }

    // ---- ロード画面をフェードアウトして、ゲーム画面を見せる ----
    if (m_isFadedOut == false)
    {
        // 消えている間も、明るさはすぐ合わせ続ける(消えたあと少しの間も、すぐ合わせる)
        g_renderingEngine->NotifyChangeScene(ADAPT_INSTANT_TIME);
        m_alpha -= DELTA_TIME / FADE_TIME;
        if (m_alpha <= 0.0f)
        {
            m_alpha = 0.0f;
            m_isFadedOut = true;
        }
        ApplyAlpha(m_alpha);
        return;
    }

    // ---- 店の外から店主に話しかけて、崖の前へ移動するまで待つ(ゲームは止めたまま) ----
    if (m_isCountdown == false)
    {
        Shopkeeper* shopkeeper = FindGO<Shopkeeper>("shopkeeper");
        if (shopkeeper != nullptr)
        {
            if (m_isIntro == false)
            {
                m_isIntro = true;
                shopkeeper->BeginIntro();
            }
            if (shopkeeper->IsIntroFinished())
            {
                // 会話が終わったので、カウントダウンへ
                m_isCountdown = true;
                SetCountText(0);
            }
            return;
        }

        // ---- (店主がいない時)ゲーム画面の上で、スタートが押されるまで待つ ----
        // スタート案内を点滅させる
        m_blinkTimer += DELTA_TIME;
        float blink = 0.6f + 0.4f * cosf(m_blinkTimer * BLINK_SPEED * 6.2832f);
        m_startFont.SetColor(Premultiply(START_COLOR, blink));
        m_startFont.SetShadowParam(true, START_EDGE_SIZE, Premultiply(START_EDGE_COLOR, blink));

        if (g_pad[0]->IsTrigger(enButtonA) || GameInput::IsDecideTrigger())
        {
            // カウントダウンへ(「スタート！」が出るまでゲームは止めたまま)
            m_isCountdown = true;
            SetCountText(0);
        }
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

    // 3・2・1 は「ドン!」の音、「スタート！」は合図の鈴の音
    SoundSource* se = NewGO<SoundSource>(0);
    if (index == COUNT_START_INDEX)
    {
        se->Init(START_BELL_SOUND_ID);
        se->SetVolume(GameSettings::GetSeVolume() * START_BELL_VOLUME);
    }
    else
    {
        se->Init(COUNT_SOUND_ID);
        se->SetVolume(GameSettings::GetSeVolume() * 0.7f);
    }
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

void Loading::UpdateGauge()
{
    m_gaugeFill.SetScale(Vector3(m_gaugeRate, 1.0f, 1.0f));
    m_gaugeFill.Update();
}

void Loading::ApplyAlpha(float alpha)
{
    m_background.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
    m_background.Update();

    m_gaugeFrame.SetMulColor(Vector4(GAUGE_EDGE_COLOR.x, GAUGE_EDGE_COLOR.y, GAUGE_EDGE_COLOR.z, alpha));
    m_gaugeFrame.Update();
    m_gaugeBack.SetMulColor(Vector4(GAUGE_BACK_COLOR.x, GAUGE_BACK_COLOR.y, GAUGE_BACK_COLOR.z, alpha));
    m_gaugeBack.Update();
    m_gaugeFill.SetMulColor(Vector4(GAUGE_FILL_COLOR.x, GAUGE_FILL_COLOR.y, GAUGE_FILL_COLOR.z, alpha));
    m_gaugeFill.Update();

    m_hint.SetAlpha(alpha);

    // 文字は色に透明度を掛けておく(文字の描画は色と透明度を掛け合わせた値を使うため)
    Vector4 white(alpha, alpha, alpha, alpha);

    m_titleFont.SetColor(white);
}

void Loading::Render(RenderContext& rc)
{
    // カウントダウン中は、カウントダウンの文字だけ
    if (m_isCountdown)
    {
        m_countFont.Draw(rc);
        return;
    }

    // ロード画面が消えた後は、ゲーム画面の上にスタート案内だけ
    //  (店主に話しかける間は、何も出さない。案内は Shopkeeper が出す)
    if (m_isFadedOut)
    {
        if (m_isIntro == false)
        {
            m_startFont.Draw(rc);
        }
        return;
    }

    m_background.Draw(rc);
    m_gaugeFrame.Draw(rc);
    m_gaugeBack.Draw(rc);
    m_gaugeFill.Draw(rc);
    m_titleFont.Draw(rc);
    m_hint.Draw(rc);
}


// ===========================================================================
// タイトルへ戻る時のロード画面(TitleLoading)
// ===========================================================================
namespace
{
    // タイトルの読み込みが終わってから、何フレーム待ってから消し始めるか
    const int TITLE_WAIT_FRAMES_AFTER_LOADED = 3;

    // ---- 起動した時のロード画面(白い画面 + 端に赤い紐。画像は SpriteGen/make_boot_loading.py で作る) ----
    //  文字とゲージは画面の真ん中に置く
    const char* BOOT_BACKGROUND_TEXTURE = "Assets/sprite/loading_boot.DDS";
    const float BOOT_STATUS_Y = 50.0f;           // 文字の上はし
    const float BOOT_STATUS_SCALE = 1.1f;
    const float BOOT_GAUGE_Y = -40.0f;           // ゲージの真ん中の高さ
    const Vector3 BOOT_GAUGE_EDGE_COLOR(0.77f, 0.13f, 0.12f);   // ふちは紐と同じ朱色
    const Vector3 BOOT_GAUGE_BACK_COLOR(0.93f, 0.91f, 0.89f);   // 後ろはうすい灰色
    const Vector4 BOOT_TEXT_COLOR(0.2f, 0.15f, 0.12f, 1.0f);    // 文字は墨色
}

TitleLoading::~TitleLoading()
{
}

bool TitleLoading::Start()
{
    if (m_isBootStyle)
    {
        // 起動した時: 白い画面 + 端に赤い紐。真ん中に「NOW LOADING...」とゲージだけ
        m_frameColor = BOOT_GAUGE_EDGE_COLOR;
        m_backColor = BOOT_GAUGE_BACK_COLOR;
        m_textColor = BOOT_TEXT_COLOR;

        m_background.Init(BOOT_BACKGROUND_TEXTURE, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT);
        m_background.SetPivot(Vector2(0.5f, 0.5f));
        m_background.SetPosition(Vector3::Zero);

        const wchar_t* text = L"NOW LOADING...";
        SetupFontRight(m_titleFont, text, EstimateWidth(text) * BOOT_STATUS_SCALE * 0.5f,
            BOOT_STATUS_Y, BOOT_STATUS_SCALE);

        SetupBar(m_gaugeFrame, GAUGE_WIDTH + GAUGE_EDGE * 2.0f, GAUGE_HEIGHT + GAUGE_EDGE * 2.0f,
            Vector2(0.5f, 0.5f), Vector3(0.0f, BOOT_GAUGE_Y, 0.0f));
        SetupBar(m_gaugeBack, GAUGE_WIDTH, GAUGE_HEIGHT,
            Vector2(0.5f, 0.5f), Vector3(0.0f, BOOT_GAUGE_Y, 0.0f));
        SetupBar(m_gaugeFill, GAUGE_WIDTH, GAUGE_HEIGHT,
            Vector2(0.0f, 0.5f), Vector3(-GAUGE_WIDTH * 0.5f, BOOT_GAUGE_Y, 0.0f));

        ApplyAlpha(1.0f);
        return true;
    }

    // 見た目はゲームの前のロード画面と同じ(凧の種類の紹介 + 右下のゲージ + 左下の操作説明)
    m_frameColor = GAUGE_EDGE_COLOR;
    m_backColor = GAUGE_BACK_COLOR;
    m_textColor = Vector4(1.0f, 1.0f, 1.0f, 1.0f);

    m_background.Init(BACKGROUND_TEXTURE, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT);
    m_background.SetPivot(Vector2(0.5f, 0.5f));
    m_background.SetPosition(Vector3::Zero);

    SetupFontRight(m_titleFont, L"NOW LOADING...", AREA_RIGHT, STATUS_Y, STATUS_SCALE);

    const float gaugeLeft = AREA_RIGHT - GAUGE_WIDTH;
    const float gaugeCenterX = AREA_RIGHT - GAUGE_WIDTH * 0.5f;
    SetupBar(m_gaugeFrame, GAUGE_WIDTH + GAUGE_EDGE * 2.0f, GAUGE_HEIGHT + GAUGE_EDGE * 2.0f,
        Vector2(0.5f, 0.5f), Vector3(gaugeCenterX, GAUGE_Y, 0.0f));
    SetupBar(m_gaugeBack, GAUGE_WIDTH, GAUGE_HEIGHT,
        Vector2(0.5f, 0.5f), Vector3(gaugeCenterX, GAUGE_Y, 0.0f));
    SetupBar(m_gaugeFill, GAUGE_WIDTH, GAUGE_HEIGHT,
        Vector2(0.0f, 0.5f), Vector3(gaugeLeft, GAUGE_Y, 0.0f));

    m_hint.Init(AREA_LEFT, HINT_TOP, HINT_SCALE);

    ApplyAlpha(1.0f);
    return true;
}

void TitleLoading::Update()
{
    m_frame++;

    // ---- ロード画面が1回表示されてから、タイトルを作る ----
    if (m_title == nullptr)
    {
        if (m_frame >= 2)
        {
            m_title = NewGO<Title>(0, "title");
        }
        return;
    }

    if (m_isReady == false)
    {
        // ロード画面の裏の 3D 画面に、明るさをすぐ合わせ続ける(白飛び対策)
        g_renderingEngine->NotifyChangeScene(ADAPT_INSTANT_TIME);

        const bool isLoaded = m_title->IsLoaded();
        if (isLoaded && m_framesAfterLoaded < TITLE_WAIT_FRAMES_AFTER_LOADED)
        {
            m_framesAfterLoaded++;
        }
        float target = m_title->GetLoadProgress() * 0.9f
            + 0.1f * (float)m_framesAfterLoaded / (float)TITLE_WAIT_FRAMES_AFTER_LOADED;
        m_gaugeRate += (target - m_gaugeRate) * GAUGE_FOLLOW;
        if (fabsf(target - m_gaugeRate) < 0.005f)
        {
            m_gaugeRate = target;
        }
        m_gaugeFill.SetScale(Vector3(m_gaugeRate, 1.0f, 1.0f));
        m_gaugeFill.Update();

        if (m_framesAfterLoaded >= TITLE_WAIT_FRAMES_AFTER_LOADED && m_gaugeRate >= 1.0f)
        {
            m_isReady = true;
        }
        return;
    }

    // ---- ふわっと消して、タイトルを見せる ----
    g_renderingEngine->NotifyChangeScene(ADAPT_INSTANT_TIME);
    m_alpha -= DELTA_TIME / FADE_TIME;
    if (m_alpha <= 0.0f)
    {
        m_alpha = 0.0f;
        ApplyAlpha(m_alpha);
        DeleteGO(this);
        return;
    }
    ApplyAlpha(m_alpha);
}

void TitleLoading::ApplyAlpha(float alpha)
{
    m_background.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
    m_background.Update();
    m_gaugeFrame.SetMulColor(Vector4(m_frameColor.x, m_frameColor.y, m_frameColor.z, alpha));
    m_gaugeFrame.Update();
    m_gaugeBack.SetMulColor(Vector4(m_backColor.x, m_backColor.y, m_backColor.z, alpha));
    m_gaugeBack.Update();
    m_gaugeFill.SetScale(Vector3(m_gaugeRate, 1.0f, 1.0f));
    m_gaugeFill.SetMulColor(Vector4(GAUGE_FILL_COLOR.x, GAUGE_FILL_COLOR.y, GAUGE_FILL_COLOR.z, alpha));
    m_gaugeFill.Update();
    m_hint.SetAlpha(alpha);
    m_titleFont.SetColor(Premultiply(m_textColor, alpha));
}

void TitleLoading::Render(RenderContext& rc)
{
    m_background.Draw(rc);
    m_gaugeFrame.Draw(rc);
    m_gaugeBack.Draw(rc);
    m_gaugeFill.Draw(rc);
    m_titleFont.Draw(rc);
    if (m_isBootStyle == false)
    {
        m_hint.Draw(rc);
    }
}
