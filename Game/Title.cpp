#include "stdafx.h"
#include "Title.h"
#include "Loading.h"
#include "Input.h"
#include "GameSettings.h"
#include "SettingsMenu.h"

namespace
{
    // 文字の大きさ(大きさ1の時)。半角1文字 ≒ 22、全角1文字 ≒ 44、高さ ≒ 44
    //  (筆文字フォントは、全角 = 1マス・半角 = 半マスにそろえて作ってある)
    const float HALF_WIDTH_CHAR = 22.0f;
    const float FULL_WIDTH_CHAR = 44.0f;
    const float FONT_HALF_HEIGHT = 22.0f;

    // ---- 画像(リザルト画面と同じもの) ----
    const char* HANSHI_TEXTURE = "Assets/sprite/hanshi.DDS";   // 半紙(SpriteGen/make_hanshi.py で作る)
    const char* WHITE_TEXTURE = "Assets/sprite/white.DDS";     // 線・ハンコのわく用

    // ---- 色(リザルト画面とそろえる) ----
    const Vector4 INK_COLOR(0.07f, 0.07f, 0.09f, 1.0f);           // 墨
    const Vector4 SHU_COLOR(0.78f, 0.16f, 0.10f, 1.0f);           // 朱(えらんでいる難易度)
    const Vector4 STAMP_COLOR(0.86f, 0.08f, 0.06f, 0.88f);        // ハンコ
    const Vector4 STAMP_EDGE_COLOR(0.62f, 0.02f, 0.02f, 0.88f);   // ハンコの文字のふち(太く見せる)
    const Vector4 GUIDE_COLOR(0.30f, 0.30f, 0.32f, 1.0f);         // 案内
    const Vector4 UNSELECTED_COLOR(0.58f, 0.56f, 0.52f, 1.0f);    // えらんでいない難易度(うすい墨)

    // ---- ゲーム名 ----
    const wchar_t* SUB_TITLE_TEXT = L"がんばれ";
    const wchar_t* TITLE_TEXT = L"凧落とし";    // ★ゲーム名を変える時はここ(変えたら FontGen/make_brush_font.py を実行)
    const float SUB_TITLE_X = -230.0f;           // 「がんばれ」は少し左に寄せて、書き出しっぽく
    const float SUB_TITLE_Y = 340.0f;
    const float SUB_TITLE_SCALE = 1.6f;
    const float TITLE_Y = 205.0f;
    const float TITLE_SCALE = 3.8f;

    // 墨の線(ゲーム名と難易度の間)
    const float RULE_Y = 70.0f;
    const float RULE_WIDTH = 980.0f;
    const float RULE_THICK = 5.0f;

    // ハンコ「冬」(ゲーム名の右下に、ななめに押す)
    const wchar_t* STAMP_TEXT = L"冬";
    const float STAMP_X = 450.0f;
    const float STAMP_Y = 150.0f;
    const float STAMP_SCALE = 1.7f;
    const float STAMP_ROTATION = -0.2f;          // 画面で時計回りが+
    const float STAMP_FRAME_PAD = 16.0f;         // 文字とわくのすき間
    const float STAMP_FRAME_THICK = 8.0f;        // わくの太さ

    // ---- 難易度えらびの見た目 ----
    const wchar_t* EASY_TEXT = L"かんたん";
    const wchar_t* HARD_TEXT = L"難しい";
    const float DIFFICULTY_Y = -30.0f;           // 「かんたん」「難しい」の真ん中の高さ
    const float EASY_X = -230.0f;                // 「かんたん」の真ん中
    const float HARD_X = 230.0f;                 // 「難しい」の真ん中
    const float SELECTED_SCALE = 1.6f;           // えらんでいる方の大きさ
    const float UNSELECTED_SCALE = 1.15f;        // えらんでいない方の大きさ
    const float MOUSE_HIT_HALF_W = 190.0f;       // マウスを乗せた時にえらぶ範囲(横の半分)
    const float MOUSE_HIT_HALF_H = 55.0f;        // マウスを乗せた時にえらぶ範囲(縦の半分)
    const float STICK_THRESHOLD = 0.5f;          // スティックをこれ以上倒したら、左右とみなす

    // ---- やめるボタン(右下) ----
    //  マウスを乗せてクリック、またはコントローラーの SELECT(BACK) ボタンでゲームを終わる
    const wchar_t* QUIT_TEXT = L"やめる";
    const wchar_t* QUIT_HOVER_TEXT = L"「やめる」";
    const float QUIT_X = 760.0f;                 // 真ん中
    const float QUIT_Y = -455.0f;
    const float QUIT_SCALE = 1.0f;
    const float QUIT_HOVER_SCALE = 1.15f;
    const float QUIT_HIT_HALF_W = 110.0f;        // マウスを乗せた時の範囲(横の半分)
    const float QUIT_HIT_HALF_H = 40.0f;         // マウスを乗せた時の範囲(縦の半分)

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

    // 文字の色に、すける量をかける(文字の描画は premultiplied alpha のため)
    Vector4 Premultiply(const Vector4& color, float alpha)
    {
        float a = color.w * alpha;
        return Vector4(color.x * a, color.y * a, color.z * a, a);
    }

    // 筆文字で、文字の真ん中が (x, y) になるように置く
    //  (回転・拡大の中心も文字の真ん中にする。Result.cpp と同じやり方)
    void SetCenter(FontRender& font, const wchar_t* text, float x, float y, float scale,
        const Vector4& color, float rotation = 0.0f)
    {
        font.SetFontType(enFontType_Brush);
        font.SetText(text);
        font.SetScale(scale);
        font.SetRotation(rotation);
        font.SetColor(color);
        font.SetPosition(Vector3(x, y, 0.0f));
        //  (エンジンの中で y は「1 - y」にされ、単位はピクセルなので、こう渡す)
        font.SetPivot(EstimateWidth(text) * 0.5f, 1.0f - FONT_HALF_HEIGHT);
    }
}

bool Title::Start()
{
    // 効果音の登録と設定の読み込みは、最初の1回だけ行う
    static bool s_soundRegistered = false;
    if (s_soundRegistered == false)
    {
        g_soundEngine->ResistWaveFileBank(0, "Assets/sound_model/oto.wav");
        g_soundEngine->ResistWaveFileBank(10, "Assets/tako_model/kami.wav");
        // 20番: スタートの合図の鈴(Game/SoundGen/make_suzu.py で作った音)
        g_soundEngine->ResistWaveFileBank(20, "Assets/sound_model/suzu.wav");
        GameSettings::Load();
        s_soundRegistered = true;
    }
    // 設定画面を先に作っておく(かくしたまま。開く時に処理落ちしないように)
    SettingsMenu::Prepare();

    // ---- 背景(半紙)。画面いっぱいに広げる ----
    m_background.Init(HANSHI_TEXTURE, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT);
    m_background.SetPosition(Vector3::Zero);
    m_background.Update();

    // ---- ゲーム名 ----
    SetCenter(m_subTitleFont, SUB_TITLE_TEXT, SUB_TITLE_X, SUB_TITLE_Y, SUB_TITLE_SCALE, INK_COLOR);
    SetCenter(m_titleFont, TITLE_TEXT, 0.0f, TITLE_Y, TITLE_SCALE, INK_COLOR);

    // 墨の線
    m_ruleLine.Init(WHITE_TEXTURE, RULE_WIDTH, RULE_THICK);
    m_ruleLine.SetPosition(Vector3(0.0f, RULE_Y, 0.0f));
    m_ruleLine.SetMulColor(Vector4(INK_COLOR.x, INK_COLOR.y, INK_COLOR.z, 0.85f));
    m_ruleLine.Update();

    // ---- ハンコ「冬」 ----
    SetCenter(m_stampFont, STAMP_TEXT, STAMP_X, STAMP_Y, STAMP_SCALE, STAMP_COLOR, STAMP_ROTATION);
    m_stampFont.SetShadowParam(true, 2.5f, STAMP_EDGE_COLOR);
    {
        // わく(4本の線)を、文字と同じだけ回す
        //  文字の回転(画面で時計回りが+)と、スプライトの回転(反時計回りが+)は向きが逆
        const float angle = -STAMP_ROTATION;
        const float c = cosf(angle);
        const float s = sinf(angle);
        Quaternion rot;
        rot.SetRotationDegZ(angle * 180.0f / 3.14159265f);

        const float halfX = EstimateWidth(STAMP_TEXT) * 0.5f * STAMP_SCALE + STAMP_FRAME_PAD;
        const float halfY = FONT_HALF_HEIGHT * STAMP_SCALE + STAMP_FRAME_PAD;
        const float frameW = halfX * 2.0f + STAMP_FRAME_THICK;
        const float frameH = halfY * 2.0f + STAMP_FRAME_THICK;
        m_stampFrame[0].Init(WHITE_TEXTURE, frameW, STAMP_FRAME_THICK);   // 上
        m_stampFrame[1].Init(WHITE_TEXTURE, frameW, STAMP_FRAME_THICK);   // 下
        m_stampFrame[2].Init(WHITE_TEXTURE, STAMP_FRAME_THICK, frameH);   // 左
        m_stampFrame[3].Init(WHITE_TEXTURE, STAMP_FRAME_THICK, frameH);   // 右
        const Vector2 offsets[4] = {
            Vector2(0.0f,  halfY),
            Vector2(0.0f, -halfY),
            Vector2(-halfX, 0.0f),
            Vector2( halfX, 0.0f),
        };
        for (int i = 0; i < 4; i++)
        {
            float ox = offsets[i].x;
            float oy = offsets[i].y;
            m_stampFrame[i].SetPosition(Vector3(STAMP_X + ox * c - oy * s, STAMP_Y + ox * s + oy * c, 0.0f));
            m_stampFrame[i].SetRotation(rot);
            m_stampFrame[i].SetMulColor(STAMP_COLOR);
            m_stampFrame[i].Update();
        }
    }

    // ---- 案内 ----
    SetCenter(m_guideFont, L"Aボタン / クリックで はじめる", 0.0f, -235.0f, 1.2f, INK_COLOR);
    SetCenter(m_selectGuideFont, L"A D / 十字キー : 難易度をえらぶ", 0.0f, -320.0f, 0.8f, GUIDE_COLOR);
    SetCenter(m_settingsGuideFont, L"ESC / START : 設定", 0.0f, -375.0f, 0.8f, GUIDE_COLOR);

    // 難易度えらび(前にえらんだ方を、最初からえらんでおく)
    ApplyDifficultyLook();

    // やめるボタン
    ApplyQuitLook();

    return true;
}

void Title::Update()
{
    // 案内の点滅(リザルト画面と同じ速さ)
    m_timer += g_gameTime->GetFrameDeltaTime();
    float blink = 0.6f + 0.4f * sinf(m_timer * 4.0f);
    m_guideFont.SetColor(Premultiply(INK_COLOR, blink));

    // 設定画面が開いている間は、タイトルの操作を受け付けない
    if (GameSettings::IsMenuOpen())
    {
        return;
    }

    // 設定画面を開く
    if (GameInput::IsEscTrigger() || GameInput::IsPadTrigger(enButtonStart))
    {
        SettingsMenu::Open();
        return;
    }

    // 難易度をえらぶ(スタートを押す前に)
    UpdateDifficultySelect();

    // やめるボタン(マウスが乗っている時のクリックは、スタートではなく「やめる」)
    UpdateQuitHover();
    if ((m_isQuitHover && GameInput::IsClickTrigger()) || GameInput::IsPadTrigger(enButtonSelect))
    {
        QuitGame();
        return;
    }

    if (g_pad[0]->IsTrigger(enButtonA) || GameInput::IsDecideTrigger())
    {
        // ロード画面を出してから、インゲームへ(Gameはロード画面が作る)
        // 優先度を高くして、インゲームの文字より上に描く
        NewGO<Loading>(10, "loading");
        DeleteGO(this);
    }
}

void Title::UpdateDifficultySelect()
{
    GameSettings::EnDifficulty select = GameSettings::GetDifficulty();

    // キーボード(← → / A D)とスティックは、押した瞬間だけ反応させる
    float stickX = g_pad[0]->GetLStickXF();
    bool left = GameInput::IsMenuLeftPress() || stickX < -STICK_THRESHOLD;
    bool right = GameInput::IsMenuRightPress() || stickX > STICK_THRESHOLD;
    if ((left && m_prevLeft == false) || g_pad[0]->IsTrigger(enButtonLeft))
    {
        select = GameSettings::enDifficultyEasy;
    }
    if ((right && m_prevRight == false) || g_pad[0]->IsTrigger(enButtonRight))
    {
        select = GameSettings::enDifficultyHard;
    }
    m_prevLeft = left;
    m_prevRight = right;

    // マウスを文字の上に乗せたら、そっちをえらぶ(そのままクリックでスタート)
    Vector2 mouse;
    if (GameInput::GetMouseUIPosition(mouse) && fabsf(mouse.y - DIFFICULTY_Y) < MOUSE_HIT_HALF_H)
    {
        if (fabsf(mouse.x - EASY_X) < MOUSE_HIT_HALF_W) { select = GameSettings::enDifficultyEasy; }
        if (fabsf(mouse.x - HARD_X) < MOUSE_HIT_HALF_W) { select = GameSettings::enDifficultyHard; }
    }

    if (select != GameSettings::GetDifficulty())
    {
        GameSettings::SetDifficulty(select);
        ApplyDifficultyLook();
    }
}

void Title::ApplyDifficultyLook()
{
    bool isHard = (GameSettings::GetDifficulty() == GameSettings::enDifficultyHard);

    // えらんでいる方は「」でかこんで、朱色で大きく
    SetCenter(m_easyFont, isHard ? EASY_TEXT : L"「かんたん」", EASY_X, DIFFICULTY_Y,
        isHard ? UNSELECTED_SCALE : SELECTED_SCALE, isHard ? UNSELECTED_COLOR : SHU_COLOR);
    SetCenter(m_hardFont, isHard ? L"「難しい」" : HARD_TEXT, HARD_X, DIFFICULTY_Y,
        isHard ? SELECTED_SCALE : UNSELECTED_SCALE, isHard ? SHU_COLOR : UNSELECTED_COLOR);

    // 説明(クリアに必要な点数など)
    wchar_t text[64];
    if (isHard)
    {
        swprintf_s(text, L"凧の動きが2倍!　合格 %d点", GameSettings::CLEAR_SCORE_HARD);
    }
    else
    {
        swprintf_s(text, L"合格 %d点", GameSettings::CLEAR_SCORE_EASY);
    }
    SetCenter(m_difficultyInfoFont, text, 0.0f, DIFFICULTY_Y - 100.0f, 0.95f, INK_COLOR);
}

void Title::UpdateQuitHover()
{
    bool hover = false;
    Vector2 mouse;
    if (GameInput::GetMouseUIPosition(mouse))
    {
        hover = fabsf(mouse.x - QUIT_X) < QUIT_HIT_HALF_W && fabsf(mouse.y - QUIT_Y) < QUIT_HIT_HALF_H;
    }
    if (hover != m_isQuitHover)
    {
        m_isQuitHover = hover;
        ApplyQuitLook();
    }
}

void Title::ApplyQuitLook()
{
    // マウスが乗っている時は「」でかこんで、朱色で少し大きく(難易度えらびと同じ見せ方)
    if (m_isQuitHover)
    {
        SetCenter(m_quitFont, QUIT_HOVER_TEXT, QUIT_X, QUIT_Y, QUIT_HOVER_SCALE, SHU_COLOR);
    }
    else
    {
        SetCenter(m_quitFont, QUIT_TEXT, QUIT_X, QUIT_Y, QUIT_SCALE, GUIDE_COLOR);
    }
}

void Title::QuitGame()
{
    // 設定を保存してから、ウィンドウのメッセージループを終わらせる
    // (ウィンドウの×ボタンを押した時と同じ終わり方)
    GameSettings::Save();
    PostQuitMessage(0);
}

void Title::Render(RenderContext& rc)
{
    // 一番うしろに半紙
    m_background.Draw(rc);
    m_ruleLine.Draw(rc);

    m_subTitleFont.Draw(rc);
    m_titleFont.Draw(rc);
    // ハンコ「冬」は出さない(もう一度出したい時は、下の // を消す)
    //for (auto& frame : m_stampFrame)
    //{
    //    frame.Draw(rc);
    //}
    //m_stampFont.Draw(rc);

    m_easyFont.Draw(rc);
    m_hardFont.Draw(rc);
    m_difficultyInfoFont.Draw(rc);
    m_selectGuideFont.Draw(rc);
    m_guideFont.Draw(rc);
    m_settingsGuideFont.Draw(rc);
    m_quitFont.Draw(rc);
}
