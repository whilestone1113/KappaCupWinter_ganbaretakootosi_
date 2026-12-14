#include "stdafx.h"
#include "Title.h"
#include "Loading.h"   // Loading / TitleLoading
#include "Input.h"
#include "GameSettings.h"
#include "SettingsMenu.h"
#include "MainMap.h"

namespace
{
    // ---- 背景の 3D ----
    //  崖の上(ふちの少し後ろ)から、雲海と向こうの山を見わたす。凧は雲海の中から上がってくる
    //  ※崖のふちは x = -250、屋台は崖の上(+X 側)。谷の雲は y = -1500〜-1200、谷の向こうの崖は x = -10000 あたり
    //  (前の、谷の中から崖を見上げるカメラ: POS(-3400,-150,-200) / TARGET(0,650,100))
    const Vector3 CAMERA_POS(450.0f, 520.0f, -250.0f);
    const Vector3 CAMERA_TARGET(-4000.0f, -400.0f, 150.0f);
    const float   CAMERA_SWAY_Z = 250.0f;     // カメラを左右にゆっくりゆらす大きさ
    const float   CAMERA_SWAY_Y = 60.0f;      // 上下
    const float   CAMERA_SWAY_SPEED = 0.1f;   // ゆれの速さ(1秒に何回)

    // 凧(4種類を順番に)
    const char* KITE_MODELS[] = {
        "Assets/tako_model/norml.tkm",
        "Assets/tako_model/speed.tkm",
        "Assets/tako_model/tank.tkm",
        "Assets/tako_model/gold.tkm",
    };
    const float KITE_SCALES[] = { 1.0f, 0.8f, 1.8f, 1.2f };   // ゲームと同じ大きさ
    const int   KITE_MODEL_NUM = 4;
    const float KITE_MIN_X = -4200.0f;       // 凧を出す範囲(崖のふちより向こう。カメラからの奥行き 1700〜4600)
    const float KITE_MAX_X = -1200.0f;
    const float KITE_SIDE_RATE = 0.6f;       // 横(z)の範囲。奥ほど広く(奥行き × この割合)
    const float KITE_START_Y = -2000.0f;     // 谷の下(雲の下)から出てくる
    const float KITE_END_Y = 2200.0f;        // ここまで上がったら、また下から
    const float KITE_MIN_SPEED = 150.0f;     // 上がる速さ(cm/秒)
    const float KITE_MAX_SPEED = 280.0f;
    const float KITE_SWAY = 40.0f;           // 横へのふらつき(cm)
    const float KITE_TILT_DEG = 8.0f;        // 左右へのかたむき(度)

    // 背景の上でも読めるように、文字にクリーム色のふちを付ける
    const Vector4 TEXT_EDGE_COLOR(0.98f, 0.95f, 0.86f, 1.0f);
    const float   TEXT_EDGE_SIZE = 3.0f;
    const float   TITLE_EDGE_SIZE = 5.0f;    // ゲーム名は大きいので太く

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
    const Vector4 EASY_COLOR(0.42f, 0.70f, 0.05f, 1.0f);          // えらんでいる「かんたん」(黄緑。雪の上でも読めるよう少し濃いめ)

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
    //  [かんたん, 難しい, 神業](GameSettings::EnDifficulty の順)
    const wchar_t* DIFFICULTY_TEXTS[] = { L"かんたん", L"難しい", L"神業" };
    const wchar_t* DIFFICULTY_SELECTED_TEXTS[] = { L"「かんたん」", L"「難しい」", L"「神業」" };
    const float DIFFICULTY_X[] = { -400.0f, 0.0f, 400.0f };   // 文字の真ん中
    const wchar_t* GOD_LOCKED_TEXT = L"？？？";                // 「神業」がまだえらべない時
    const wchar_t* GOD_LOCK_HINT_TEXT = L"「難しい」で10000点以上とると解放";
    // 鍵のマーク(SpriteGen/make_lock_icon.py で作る)。「？？？」の左に置く
    const char* LOCK_ICON_TEXTURE = "Assets/sprite/icon_lock.DDS";
    const float LOCK_ICON_SIZE = 58.0f;
    const float LOCK_ICON_GAP = 14.0f;           // 「？？？」とのすき間
    const float DIFFICULTY_Y = -30.0f;           // 難易度の文字の真ん中の高さ
    const float SELECTED_SCALE = 1.6f;           // えらんでいる方の大きさ
    const float UNSELECTED_SCALE = 1.15f;        // えらんでいない方の大きさ
    const float MOUSE_HIT_HALF_W = 170.0f;       // マウスを乗せた時にえらぶ範囲(横の半分)
    const float MOUSE_HIT_HALF_H = 55.0f;        // マウスを乗せた時にえらぶ範囲(縦の半分)
    const float STICK_THRESHOLD = 0.5f;          // スティックをこれ以上倒したら、左右とみなす

    // ---- 神の羽子板(「神業」をクリアすると出てくる) ----
    const wchar_t* ONE_SHOT_TEXT = L"神の羽子板(一撃・能力ぜんぶ)";

    // ---- 下の操作案内の画像(SpriteGen/make_title_guide.py で作る。大きさは画像と同じにする) ----
    const char* KEY_GUIDE_TEXTURE = "Assets/sprite/title_guide.DDS";
    const char* KEY_GUIDE_ONESHOT_TEXTURE = "Assets/sprite/title_guide_oneshot.DDS";
    const float KEY_GUIDE_WIDTH = 672.0f;
    const float KEY_GUIDE_ONESHOT_WIDTH = 1040.0f;
    const float KEY_GUIDE_HEIGHT = 64.0f;
    const float KEY_GUIDE_Y = -335.0f;           // 真ん中の高さ
    // 文字の右の ON / OFF スイッチ(設定画面と同じ画像)
    const char* SWITCH_ON_TEXTURE = "Assets/sprite/switch_on.DDS";
    const char* SWITCH_OFF_TEXTURE = "Assets/sprite/switch_off.DDS";
    const float SWITCH_WIDTH = 132.0f;
    const float SWITCH_HEIGHT = 44.0f;
    const float SWITCH_GAP = 24.0f;              // 文字とスイッチの間
    const float ONE_SHOT_Y = -178.0f;            // 文字の真ん中の高さ(難易度の説明と「はじめる」の間)
    const float ONE_SHOT_SCALE = 0.85f;
    const float ONE_SHOT_HIT_HALF_W = 380.0f;    // マウスを乗せた時の範囲
    const float ONE_SHOT_HIT_HALF_H = 25.0f;
    const Vector4 GOLD_INK_COLOR(0.72f, 0.50f, 0.05f, 1.0f);   // 「神業」「神の羽子板」の金色

    // ---- はじめる前の確認 ----
    const float CONFIRM_Y = -20.0f;              // わくの真ん中の高さ
    const float CONFIRM_W = 1250.0f;             // わくの大きさ
    const float CONFIRM_H = 430.0f;
    const float CONFIRM_CHOICE_X = 210.0f;       // 「はい」「いいえ」の真ん中(±)
    const float CONFIRM_CHOICE_Y = -60.0f;
    const float CONFIRM_HIT_HALF_W = 150.0f;     // マウスを乗せた時の範囲
    const float CONFIRM_HIT_HALF_H = 50.0f;
    const Vector4 CONFIRM_VEIL_COLOR(0.0f, 0.0f, 0.0f, 0.45f);
    const Vector4 CONFIRM_BACK_COLOR(0.97f, 0.94f, 0.86f, 0.94f);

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
    // 読み込みを1段ずつ進める(1フレームで全部すると、長く止まってしまうため)
    switch (m_loadStep)
    {
    case 0:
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
        break;
    }
    case 1:
        // ゲームと同じマップ(崖・屋台・雲)。名前はゲームのマップ("mainMap")と分けておく
        //  タイトルでは歩かないので、当たり判定は作らない(読み込みを軽くする)
        m_map = NewGO<MainMap>(0, "titleMap");
        m_map->SetCollisionEnabled(false);
        break;
    case 2:
        // ---- 背景の 3D(空と、上がっていく凧) ----
        InitScene();
        break;
    default:
        InitUi();
        break;
    }
    m_loadStep++;
    return IsLoaded();
}

void Title::InitUi()
{
    // ---- ゲーム名 ----
    SetCenter(m_subTitleFont, SUB_TITLE_TEXT, SUB_TITLE_X, SUB_TITLE_Y, SUB_TITLE_SCALE, INK_COLOR);
    SetCenter(m_titleFont, TITLE_TEXT, 0.0f, TITLE_Y, TITLE_SCALE, INK_COLOR);
    m_subTitleFont.SetShadowParam(true, TITLE_EDGE_SIZE, TEXT_EDGE_COLOR);
    m_titleFont.SetShadowParam(true, TITLE_EDGE_SIZE, TEXT_EDGE_COLOR);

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
    SetCenter(m_guideFont, L"STARTボタン / クリックで はじめる", 0.0f, -235.0f, 1.2f, INK_COLOR);
    // 下の操作案内(キーの絵と説明を1枚の画像にしてある。神の羽子板を解放した後は「W S : 神の羽子板」も入った方)
    //  ※画像を作りなおして大きさが変わったら、KEY_GUIDE_* も合わせる
    if (GameSettings::IsOneShotUnlocked())
    {
        m_keyGuide.Init(KEY_GUIDE_ONESHOT_TEXTURE, KEY_GUIDE_ONESHOT_WIDTH, KEY_GUIDE_HEIGHT);
    }
    else
    {
        m_keyGuide.Init(KEY_GUIDE_TEXTURE, KEY_GUIDE_WIDTH, KEY_GUIDE_HEIGHT);
    }
    m_keyGuide.SetPivot(Vector2(0.5f, 0.5f));
    m_keyGuide.SetPosition(Vector3(0.0f, KEY_GUIDE_Y, 0.0f));
    m_keyGuide.Update();

    // 「神業」の解放のしかた(えらべない時だけ出す。「？？？」の下)
    SetCenter(m_godLockFont, GOD_LOCK_HINT_TEXT, DIFFICULTY_X[GameSettings::enDifficultyGod], DIFFICULTY_Y - 52.0f, 0.55f, GUIDE_COLOR);
    // 鍵のマーク(えらべない時だけ出す。「？？？」の左)
    {
        const float textHalf = EstimateWidth(GOD_LOCKED_TEXT) * UNSELECTED_SCALE * 0.5f;
        const float x = DIFFICULTY_X[GameSettings::enDifficultyGod] - textHalf - LOCK_ICON_GAP - LOCK_ICON_SIZE * 0.5f;
        m_godLockIcon.Init(LOCK_ICON_TEXTURE, LOCK_ICON_SIZE, LOCK_ICON_SIZE);
        m_godLockIcon.SetPivot(Vector2(0.5f, 0.5f));
        m_godLockIcon.SetPosition(Vector3(x, DIFFICULTY_Y, 0.0f));
        m_godLockIcon.Update();
    }

    // 難易度えらび(前にえらんだ方を、最初からえらんでおく)
    ApplyDifficultyLook();

    // 神の羽子板: 文字 + ON / OFF スイッチを、まとめて真ん中にそろえる
    {
        const float textW = EstimateWidth(ONE_SHOT_TEXT) * ONE_SHOT_SCALE;
        const float left = -(textW + SWITCH_GAP + SWITCH_WIDTH) * 0.5f;
        SetCenter(m_oneShotFont, ONE_SHOT_TEXT, left + textW * 0.5f, ONE_SHOT_Y, ONE_SHOT_SCALE, INK_COLOR);
        const Vector3 switchPos(left + textW + SWITCH_GAP, ONE_SHOT_Y, 0.0f);
        m_oneShotSwitchOn.Init(SWITCH_ON_TEXTURE, SWITCH_WIDTH, SWITCH_HEIGHT);
        m_oneShotSwitchOn.SetPivot(Vector2(0.0f, 0.5f));
        m_oneShotSwitchOn.SetPosition(switchPos);
        m_oneShotSwitchOn.Update();
        m_oneShotSwitchOff.Init(SWITCH_OFF_TEXTURE, SWITCH_WIDTH, SWITCH_HEIGHT);
        m_oneShotSwitchOff.SetPivot(Vector2(0.0f, 0.5f));
        m_oneShotSwitchOff.SetPosition(switchPos);
        m_oneShotSwitchOff.Update();
    }
    ApplyOneShotLook();

    // やめるボタン
    ApplyQuitLook();

    // 背景の上でも読めるように、ふちどりを付ける(色を変えても、ふちはそのまま)
    FontRender* edgeFonts[] = {
        &m_guideFont,
        &m_difficultyFonts[0], &m_difficultyFonts[1], &m_difficultyFonts[2], &m_godLockFont,
        &m_difficultyInfoFont, &m_oneShotFont, &m_quitFont,
    };
    for (FontRender* font : edgeFonts)
    {
        font->SetShadowParam(true, TEXT_EDGE_SIZE, TEXT_EDGE_COLOR);
    }

    // はじめる前の確認(出すまでは描かない)
    m_confirmVeil.Init(WHITE_TEXTURE, 1920.0f, 1080.0f);
    m_confirmVeil.SetMulColor(CONFIRM_VEIL_COLOR);
    m_confirmVeil.Update();
    m_confirmBack.Init(WHITE_TEXTURE, CONFIRM_W, CONFIRM_H);
    m_confirmBack.SetPosition(Vector3(0.0f, CONFIRM_Y, 0.0f));
    m_confirmBack.SetMulColor(CONFIRM_BACK_COLOR);
    m_confirmBack.Update();
    SetCenter(m_confirmGuideFont,
        L"えらぶ：A D / 十字キー　　決定：クリック・Enter / Aボタン　　もどる：Esc / Bボタン",
        0.0f, CONFIRM_Y - CONFIRM_H * 0.5f + 40.0f, 0.6f, GUIDE_COLOR);
}

Title::~Title()
{
    DeleteScene();
}

void Title::InitScene()
{
    // (マップは Start の前の段で作っている)

    // 空
    m_sky = NewGO<SkyCube>(0, "titleSky");
    m_sky->SetType(enSkyCubeType_Day);
    m_sky->SetScale(2000.0f);
    m_sky->SetLuminance(1.0f);

    // 凧
    for (int i = 0; i < KITE_NUM; i++)
    {
        TitleKite& kite = m_kites[i];
        const int type = i % KITE_MODEL_NUM;
        kite.model.Init(KITE_MODELS[type]);
        const float s = KITE_SCALES[type];
        kite.model.SetScale(Vector3(s, s, s));
        ResetKite(kite, true);
    }

    // カメラ(ゲームと同じ、近く・遠くの見える範囲)
    g_camera3D->SetNear(10.0f);
    g_camera3D->SetFar(30000.0f);

    // レイトレーシングは使わない(重いため)。明るさの自動調整も、この画面に合わせる
    g_renderingEngine->DisableRaytracing();
    g_renderingEngine->NotifyChangeScene(0.3f);

    UpdateScene();
}

void Title::ResetKite(TitleKite& kite, bool isFirst)
{
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    kite.position.x = KITE_MIN_X + (KITE_MAX_X - KITE_MIN_X) * unit(m_rand);
    // 奥ほど横に広く置く(カメラから見て、画面の中に入るように)
    const float depth = kite.position.x - CAMERA_POS.x;
    kite.position.z = CAMERA_POS.z + (unit(m_rand) * 2.0f - 1.0f) * depth * KITE_SIDE_RATE;
    // 最初はばらばらの高さに置いて、すぐ何体も見えるようにする
    kite.position.y = isFirst
        ? KITE_START_Y + (KITE_END_Y - KITE_START_Y) * unit(m_rand)
        : KITE_START_Y - 300.0f * unit(m_rand);
    kite.speed = KITE_MIN_SPEED + (KITE_MAX_SPEED - KITE_MIN_SPEED) * unit(m_rand);
    kite.phase = unit(m_rand) * 6.2832f;
}

void Title::UpdateScene()
{
    float deltaTime = g_gameTime->GetFrameDeltaTime();
    if (deltaTime > 0.1f) { deltaTime = 0.1f; }   // 読み込みなどで止まった時に、ワープしないように

    // カメラを、ゆっくり左右・上下にゆらす
    const float t = m_timer * CAMERA_SWAY_SPEED * 6.2832f;
    Vector3 cameraPos = CAMERA_POS;
    cameraPos.z += sinf(t) * CAMERA_SWAY_Z;
    cameraPos.y += sinf(t * 1.3f) * CAMERA_SWAY_Y;
    g_camera3D->SetPosition(cameraPos);
    g_camera3D->SetTarget(CAMERA_TARGET);
    g_camera3D->Update();
    if (m_sky != nullptr)
    {
        m_sky->SetPosition(cameraPos);
    }

    // 凧を上げる。上まで行ったら、また谷の下から
    for (TitleKite& kite : m_kites)
    {
        kite.position.y += kite.speed * deltaTime;
        if (kite.position.y > KITE_END_Y)
        {
            ResetKite(kite, false);
        }
        const float sway = sinf(m_timer * 1.1f + kite.phase);
        Vector3 pos = kite.position;
        pos.z += sway * KITE_SWAY;

        // カメラのほうを向けて(Enemy::FaceTo と同じ計算)、風で少しかたむける
        const float dx = cameraPos.x - pos.x;
        const float dz = cameraPos.z - pos.z;
        Quaternion tilt, yaw;
        tilt.SetRotationDegX(sway * KITE_TILT_DEG);
        yaw.SetRotationY(atan2f(-dz, dx));
        Quaternion rot = tilt;
        rot.Multiply(yaw);

        kite.model.SetPosition(pos);
        kite.model.SetRotation(rot);
        kite.model.Update();
    }
}

void Title::DeleteScene()
{
    if (m_map != nullptr)
    {
        DeleteGO(m_map);
        m_map = nullptr;
    }
    if (m_sky != nullptr)
    {
        DeleteGO(m_sky);
        m_sky = nullptr;
    }
}

void Title::Update()
{
    // 案内の点滅(リザルト画面と同じ速さ)
    m_timer += g_gameTime->GetFrameDeltaTime();
    float blink = 0.6f + 0.4f * sinf(m_timer * 4.0f);
    m_guideFont.SetColor(Premultiply(INK_COLOR, blink));

    // 背景の凧とカメラ(設定画面を開いている間も動かす)
    UpdateScene();

    // ロード画面(TitleLoading)が出ている間は、操作を受け付けない
    if (FindGO<TitleLoading>(TitleLoading::NAME) != nullptr)
    {
        return;
    }

    // 設定画面で神の羽子板を切りかえたら、表示を合わせる
    if (m_shownOneShotOn != GameSettings::IsOneShotOn())
    {
        ApplyOneShotLook();
    }

    // 設定画面が開いている間は、タイトルの操作を受け付けない
    if (GameSettings::IsMenuOpen())
    {
        return;
    }

    // はじめる前の確認を出している間は、そちらだけ動かす
    if (m_isConfirm)
    {
        UpdateConfirm();
        return;
    }

    // 設定画面を開く(キーボードは Esc、コントローラーは Aボタン)
    if (GameInput::IsEscTrigger() || GameInput::IsPadTrigger(enButtonA))
    {
        SettingsMenu::Open();
        return;
    }

    // 難易度をえらぶ(スタートを押す前に)
    UpdateDifficultySelect();

    // 神の羽子板の切りかえ(マウスが乗っている時のクリックは、スタートではなく切りかえ)
    UpdateOneShotToggle();
    if (m_isOneShotHover && GameInput::IsClickTrigger())
    {
        return;
    }

    // やめるボタン(マウスが乗っている時のクリックは、スタートではなく「やめる」)
    UpdateQuitHover();
    if ((m_isQuitHover && GameInput::IsClickTrigger()) || GameInput::IsPadTrigger(enButtonSelect))
    {
        QuitGame();
        return;
    }

    // はじめる(コントローラーは STARTボタン。Aボタンは設定画面を開くのに使う)
    if (GameInput::IsPadTrigger(enButtonStart) || GameInput::IsDecideTrigger())
    {
        // すぐには始めず、「この難易度で はじめますか？」と確認する
        OpenConfirm();
    }
}

void Title::OpenConfirm()
{
    m_isConfirm = true;
    m_confirmCursor = 0;   // 最初は「はい」
    // 今おしているキーで、すぐカーソルが動かないように(はなすまで反応させない)
    m_prevLeft = true;
    m_prevRight = true;

    // 「「難しい」で はじめますか？」(「神業」は金色)
    const int difficulty = (int)GameSettings::GetDifficulty();
    wchar_t text[64];
    swprintf_s(text, L"%lsで はじめますか？", DIFFICULTY_SELECTED_TEXTS[difficulty]);
    SetCenter(m_confirmFont, text, 0.0f, CONFIRM_Y + 125.0f, 1.3f,
        GameSettings::IsGod() ? GOLD_INK_COLOR : INK_COLOR);

    // 説明(難易度の説明と同じ。神の羽子板を使う時は、それも書く)
    wchar_t info[128];
    switch (difficulty)
    {
    case GameSettings::enDifficultyHard:
        swprintf_s(info, L"凧の動きが2倍!　合格 %d点", GameSettings::CLEAR_SCORE_HARD);
        break;
    case GameSettings::enDifficultyGod:
        swprintf_s(info, L"凧の動きが4倍!　タンクはHP5、凧も多い　合格 %d点", GameSettings::CLEAR_SCORE_GOD);
        break;
    default:
        swprintf_s(info, L"合格 %d点", GameSettings::CLEAR_SCORE_EASY);
        break;
    }
    if (GameSettings::IsOneShotOn())
    {
        wcscat_s(info, L"　(神の羽子板を使う)");
    }
    SetCenter(m_confirmInfoFont, info, 0.0f, CONFIRM_Y + 50.0f, 0.8f, GUIDE_COLOR);

    ApplyConfirmLook();
}

void Title::UpdateConfirm()
{
    // もどる(Esc / Bボタン)
    if (GameInput::IsEscTrigger() || GameInput::IsPadTrigger(enButtonB))
    {
        m_isConfirm = false;
        return;
    }

    int cursor = m_confirmCursor;

    // ← → / A D / スティック / 十字キー(押した瞬間)
    float stickX = g_pad[0]->GetLStickXF();
    bool left = GameInput::IsMenuLeftPress() || stickX < -STICK_THRESHOLD;
    bool right = GameInput::IsMenuRightPress() || stickX > STICK_THRESHOLD;
    if ((left && m_prevLeft == false) || g_pad[0]->IsTrigger(enButtonLeft)) { cursor = 0; }
    if ((right && m_prevRight == false) || g_pad[0]->IsTrigger(enButtonRight)) { cursor = 1; }
    m_prevLeft = left;
    m_prevRight = right;

    // マウスを乗せたら、そっちをえらぶ
    bool isHover = false;
    Vector2 mouse;
    if (GameInput::GetMouseUIPosition(mouse) && fabsf(mouse.y - CONFIRM_CHOICE_Y) < CONFIRM_HIT_HALF_H)
    {
        if (fabsf(mouse.x + CONFIRM_CHOICE_X) < CONFIRM_HIT_HALF_W) { cursor = 0; isHover = true; }
        if (fabsf(mouse.x - CONFIRM_CHOICE_X) < CONFIRM_HIT_HALF_W) { cursor = 1; isHover = true; }
    }

    if (cursor != m_confirmCursor)
    {
        m_confirmCursor = cursor;
        ApplyConfirmLook();
    }

    // 決定(Enter / Space / Aボタン、またはえらんでいる方をクリック)
    const bool decide = GameInput::IsMenuDecideTrigger() || g_pad[0]->IsTrigger(enButtonA)
        || (isHover && GameInput::IsClickTrigger());
    if (decide == false)
    {
        return;
    }
    if (m_confirmCursor == 0)
    {
        StartGame();
    }
    else
    {
        m_isConfirm = false;
    }
}

void Title::ApplyConfirmLook()
{
    const bool isYes = (m_confirmCursor == 0);
    SetCenter(m_confirmYesFont, isYes ? L"「はい」" : L"はい", -CONFIRM_CHOICE_X, CONFIRM_CHOICE_Y,
        isYes ? 1.4f : 1.1f, isYes ? SHU_COLOR : UNSELECTED_COLOR);
    SetCenter(m_confirmNoFont, isYes ? L"いいえ" : L"「いいえ」", CONFIRM_CHOICE_X, CONFIRM_CHOICE_Y,
        isYes ? 1.1f : 1.4f, isYes ? UNSELECTED_COLOR : SHU_COLOR);
}

void Title::StartGame()
{
    // (ここから先は、Loading がロード画面を出して Game を作る)
    // ロード画面を出してから、インゲームへ(Gameはロード画面が作る)
    // 優先度を高くして、インゲームの文字より上に描く
    NewGO<Loading>(10, "loading");
    DeleteScene();   // 背景のマップと空も片づける(ゲームが自分のを作る)
    DeleteGO(this);
}

void Title::UpdateDifficultySelect()
{
    int select = (int)GameSettings::GetDifficulty();
    // えらべる一番右(「神業」は解放されるまでえらべない)
    const int maxSelect = GameSettings::IsGodUnlocked() ? GameSettings::enDifficultyGod : GameSettings::enDifficultyHard;

    // キーボード(← → / A D)とスティックは、押した瞬間だけ反応させる。1つずつとなりへ動く
    float stickX = g_pad[0]->GetLStickXF();
    bool left = GameInput::IsMenuLeftPress() || stickX < -STICK_THRESHOLD;
    bool right = GameInput::IsMenuRightPress() || stickX > STICK_THRESHOLD;
    if ((left && m_prevLeft == false) || g_pad[0]->IsTrigger(enButtonLeft))
    {
        select--;
    }
    if ((right && m_prevRight == false) || g_pad[0]->IsTrigger(enButtonRight))
    {
        select++;
    }
    m_prevLeft = left;
    m_prevRight = right;

    // マウスを文字の上に乗せたら、そっちをえらぶ(そのままクリックでスタート)
    Vector2 mouse;
    if (GameInput::GetMouseUIPosition(mouse) && fabsf(mouse.y - DIFFICULTY_Y) < MOUSE_HIT_HALF_H)
    {
        for (int i = 0; i <= maxSelect; i++)
        {
            if (fabsf(mouse.x - DIFFICULTY_X[i]) < MOUSE_HIT_HALF_W) { select = i; }
        }
    }

    if (select < 0) { select = 0; }
    if (select > maxSelect) { select = maxSelect; }

    if (select != (int)GameSettings::GetDifficulty())
    {
        GameSettings::SetDifficulty((GameSettings::EnDifficulty)select);
        ApplyDifficultyLook();
    }
}

void Title::ApplyDifficultyLook()
{
    // まだえらべないのに「神業」になっていたら(念のため)、「難しい」にもどす
    if (GameSettings::IsGod() && GameSettings::IsGodUnlocked() == false)
    {
        GameSettings::SetDifficulty(GameSettings::enDifficultyHard);
    }
    const int selected = (int)GameSettings::GetDifficulty();

    // えらんでいる方は「」でかこんで、朱色で大きく(「神業」は金色)
    for (int i = 0; i < DIFFICULTY_NUM; i++)
    {
        const bool isSelected = (i == selected);
        const bool isGod = (i == GameSettings::enDifficultyGod);
        const wchar_t* text = isSelected ? DIFFICULTY_SELECTED_TEXTS[i] : DIFFICULTY_TEXTS[i];
        Vector4 color = isSelected ? SHU_COLOR : UNSELECTED_COLOR;
        if (isGod && isSelected) { color = GOLD_INK_COLOR; }
        if (i == GameSettings::enDifficultyEasy && isSelected) { color = EASY_COLOR; }
        if (isGod && GameSettings::IsGodUnlocked() == false)
        {
            text = GOD_LOCKED_TEXT;
            color = UNSELECTED_COLOR;
        }
        SetCenter(m_difficultyFonts[i], text, DIFFICULTY_X[i], DIFFICULTY_Y,
            isSelected ? SELECTED_SCALE : UNSELECTED_SCALE, color);
    }

    // 説明(クリアに必要な点数など)
    wchar_t text[96];
    switch (selected)
    {
    case GameSettings::enDifficultyHard:
        swprintf_s(text, L"凧の動きが2倍!　合格 %d点", GameSettings::CLEAR_SCORE_HARD);
        break;
    case GameSettings::enDifficultyGod:
        swprintf_s(text, L"凧の動きが4倍!　タンクはHP5、凧も多い　合格 %d点", GameSettings::CLEAR_SCORE_GOD);
        break;
    default:
        swprintf_s(text, L"合格 %d点", GameSettings::CLEAR_SCORE_EASY);
        break;
    }
    SetCenter(m_difficultyInfoFont, text, 0.0f, DIFFICULTY_Y - 100.0f, 0.95f, INK_COLOR);
}

void Title::UpdateOneShotToggle()
{
    m_isOneShotHover = false;
    if (GameSettings::IsOneShotUnlocked() == false)
    {
        return;
    }

    // W S / ↑ ↓ / 十字キー上下(押した瞬間)、またはクリックで切りかえる
    bool up = GameInput::IsMenuUpPress();
    bool down = GameInput::IsMenuDownPress();
    bool toggle = (up && m_prevUp == false) || (down && m_prevDown == false)
        || g_pad[0]->IsTrigger(enButtonUp) || g_pad[0]->IsTrigger(enButtonDown);
    m_prevUp = up;
    m_prevDown = down;

    Vector2 mouse;
    if (GameInput::GetMouseUIPosition(mouse)
        && fabsf(mouse.x) < ONE_SHOT_HIT_HALF_W && fabsf(mouse.y - ONE_SHOT_Y) < ONE_SHOT_HIT_HALF_H)
    {
        m_isOneShotHover = true;
        if (GameInput::IsClickTrigger()) { toggle = true; }
    }

    if (toggle)
    {
        GameSettings::SetOneShotOn(GameSettings::IsOneShotOn() == false);
        ApplyOneShotLook();
    }
}

void Title::ApplyOneShotLook()
{
    // 文字はそのまま。スイッチは Render で、今の状態のほうを出す
    m_shownOneShotOn = GameSettings::IsOneShotOn();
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
    // 背景の凧(崖と空は、MainMap と SkyCube が描く)
    for (TitleKite& kite : m_kites)
    {
        kite.model.Draw(rc);
    }

    m_ruleLine.Draw(rc);

    m_subTitleFont.Draw(rc);
    m_titleFont.Draw(rc);
    // ハンコ「冬」は出さない(もう一度出したい時は、下の // を消す)
    //for (auto& frame : m_stampFrame)
    //{
    //    frame.Draw(rc);
    //}
    //m_stampFont.Draw(rc);

    for (FontRender& font : m_difficultyFonts)
    {
        font.Draw(rc);
    }
    if (GameSettings::IsGodUnlocked() == false)
    {
        m_godLockIcon.Draw(rc);
        m_godLockFont.Draw(rc);
    }
    m_difficultyInfoFont.Draw(rc);
    if (GameSettings::IsOneShotUnlocked())
    {
        m_oneShotFont.Draw(rc);
        if (GameSettings::IsOneShotOn())
        {
            m_oneShotSwitchOn.Draw(rc);
        }
        else
        {
            m_oneShotSwitchOff.Draw(rc);
        }
    }
    m_guideFont.Draw(rc);
    m_keyGuide.Draw(rc);
    m_quitFont.Draw(rc);

    // はじめる前の確認(一番上に描く)
    if (m_isConfirm)
    {
        m_confirmVeil.Draw(rc);
        m_confirmBack.Draw(rc);
        m_confirmFont.Draw(rc);
        m_confirmInfoFont.Draw(rc);
        m_confirmYesFont.Draw(rc);
        m_confirmNoFont.Draw(rc);
        m_confirmGuideFont.Draw(rc);
    }
}
