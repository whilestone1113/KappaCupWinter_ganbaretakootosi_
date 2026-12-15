#include "stdafx.h"
#include "Shopkeeper.h"
#include "Player.h"
#include "GameCamera.h"
#include "GameSettings.h"
#include "Input.h"
#include "UiSound.h"
#include "Enemy.h"
#include "Game.h"

namespace
{
    // ---- 店主 ----
    //  屋台(凧落とし屋)の中、カウンターの後ろの右がわに立つ
    //  (まん中はゲーム中にプレイヤーが立つので空けておく)
    //  ※屋台の位置は Game/MapGen/gen_stage.py の YATAI_CENTER_X / YATAI_CENTER_Z
    const Vector3 SHOPKEEPER_POS(800.0f, 0.0f, 905.0f);
    const float   SHOPKEEPER_SCALE = 1.0f;       // モデルの大きさ(1.0 で高さ約113cm)
    const float   SHOPKEEPER_ANGLE = 180.0f;     // 向き(度)。広場(-Z)のほうを向かせる(丸い形なので見た目はほぼ変わらない)
    const float   FACE_HEIGHT = 96.0f;           // 顔(頭の玉のまん中)の高さ(話す時にカメラを向ける所)
    const float   HEAD_MARK_HEIGHT = 128.0f;     // 頭の上の「▼」の高さ

    // 息をしているように、ゆっくり少しだけ縦にのび縮みさせる
    const float   BREATH_SPEED = 0.5f;           // 1秒に何回
    const float   BREATH_AMOUNT = 0.015f;        // のび縮みの大きさ(1.5%)
    // しゃべっている間は、ぴょこぴょこ小さくはねる
    const float   TALK_BOUNCE_SPEED = 3.0f;      // 1秒に何回
    const float   TALK_BOUNCE_HEIGHT = 2.5f;     // はねる高さ(cm)

    // 話しかけられる距離(店主からの横の距離)
    const float TALK_DISTANCE = 300.0f;

    // カメラを店主に向ける速さ(1フレームで残りの何割回すか)
    const float TURN_FOLLOW = 0.12f;

    // ---- 会話 ----
    const wchar_t* LINES[] = {
        L"へい、いらっしゃい！\nここは「凧落とし屋」だよ。",
        L"谷から上がってくる凧を、\n羽子板で羽根を打って落としておくれ。",
        L"金色の凧を落とすと、しばらく\n連射・散弾・即着弾のどれかが使えるぞ。",
        L"何枚も落とせば、力が重なるぞ。\n連射で散弾なんてのも、夢じゃない！",
        L"時間は3分。最後には大きな凧も出てくるから、\n気をつけな！",
        L"凧を上まで逃がしちまうと、\n点が少し減っちまうよ。",
        L"さあ、崖のふちで谷をねらっておくれ。\nいっちょ、たのむよ！",
    };
    const int   LINE_NUM = sizeof(LINES) / sizeof(LINES[0]);
    // 「神業」の時だけ、最後の文の前に足す(ペナルティタイプ(紫の凧)の説明)
    const wchar_t* GOD_LINES[] = {
        L"それと「神業」じゃ、紫の「ペナルティタイプ」が\n出てくる。あれに当てると、点が減っちまうぞ！",
        L"ペナルティタイプは、撃たずに見逃してやりな。\n逃げきったら、おまけの点をやるよ。",
    };
    // 会話をとばす(Tab / Yボタン)。会話の箱の右上に出す
    const wchar_t* SKIP_TEXT = L"Tab / Yボタン：スキップ";
    const float SKIP_SCALE = 0.6f;
    const float CHAR_SPEED = 40.0f;              // 1秒に出す文字の数
    // 文字が出る時の「ピッ」の間(秒)。0.01 なら1文字ごとに鳴る。大きくすると間引く(0.045 でほぼ2文字に1回)
    const float TALK_SOUND_INTERVAL = 0.01f;

    // ---- 試し打ち ----
    //  会話のあとに聞く。「試し打ちする」なら、崖の前で凧を PRACTICE_GOAL 個落とすまで練習できる
    //  (練習中も時間は減らない。練習で取った点と撃墜数は、本番の前に 0 に戻す)
    const wchar_t* CHOICE_QUESTION = L"本番の前に、試し打ちしていくかい？";
    const wchar_t* CHOICE_TEXTS[] = { L"試し打ちする", L"すぐ本番へ" };
    const float CHOICE_X[] = { -220.0f, 220.0f };   // 答えの真ん中の x(会話の箱の中)
    const float CHOICE_Y = -360.0f;                  // 答えの文字の上はし(会話の箱の下のほう。箱の真ん中は BOX_Y)
    const float CHOICE_SCALE = 0.9f;
    const float CHOICE_CURSOR_WIDTH = 380.0f;        // えらんでいる答えの後ろの帯
    // 操作の説明(会話の箱のすぐ下)。※←や▶はフォントに無いので使わない
    // 操作の案内(キーの絵 + 説明。タイトルの案内と同じ見た目。SpriteGen/make_choice_guide.py で作る)
    const char* CHOICE_GUIDE_TEXTURE = "Assets/sprite/choice_guide.DDS";
    const float CHOICE_GUIDE_WIDTH = 597.0f;
    const float CHOICE_GUIDE_HEIGHT = 64.0f;
    const float CHOICE_GUIDE_Y = -468.0f;            // 真ん中の高さ(会話の箱のすぐ下)
    const float CHOICE_CURSOR_HEIGHT = 50.0f;
    const Vector4 CHOICE_CURSOR_COLOR(0.85f, 0.65f, 0.25f, 0.35f);
    const Vector4 CHOICE_OFF_COLOR(0.6f, 0.6f, 0.6f, 1.0f);   // えらんでいない答え(灰色)
    const float STICK_THRESHOLD = 0.5f;              // スティックをこれ以上倒したら、答えを動かす

    const int   PRACTICE_GOAL = 5;                   // 何個落としたら試し打ちおしまいか
    const float PRACTICE_TEXT_Y = 400.0f;            // 試し打ちの案内の上はし(上の「残り時間」の下)
    const float PRACTICE_SKIP_Y = 345.0f;
    const wchar_t* PRACTICE_SKIP_TEXT = L"Enter / Yボタン で試し打ちを終える";
    const float PRACTICE_END_TIME = 1.8f;            // 店主のひとことを出しておく時間(秒)
    // 試し打ちを終えるかの確認(会話の箱の中。答えは CHOICE_X の左右)
    const wchar_t* PRACTICE_CONFIRM_TEXT = L"チュートリアルを終えますか？";
    const wchar_t* PRACTICE_CONFIRM_GOAL_TEXT = L"いい腕だ！　チュートリアルを終えますか？";
    const wchar_t* CONFIRM_TEXTS[] = { L"はい", L"いいえ" };
    // 「いいえ」のあと(自由に試し打ち)
    const wchar_t* PRACTICE_FREE_TEXT = L"自由に試し打ち中　本番は、屋台の店主に話しかけてね";
    const wchar_t* PRACTICE_START_TEXT = L"よし、腕はあったまったね！\nさあ、本番いくよ！";

    // 会話の箱(画面の下の真ん中。画面の真ん中が 0,0。右と上がプラス)
    const float BOX_WIDTH = 1000.0f;
    const float BOX_HEIGHT = 180.0f;
    const float BOX_EDGE = 4.0f;
    const float BOX_Y = -330.0f;                 // 箱の真ん中の高さ
    const float TEXT_SCALE = 0.85f;
    const Vector4 BOX_EDGE_COLOR(0.85f, 0.65f, 0.25f, 1.0f);   // 金色
    const Vector4 BOX_BACK_COLOR(0.05f, 0.07f, 0.14f, 0.88f);  // こん色(少しすける)
    const Vector4 NAME_PLATE_COLOR(0.82f, 0.2f, 0.15f, 1.0f);  // 朱色
    const float NAME_PLATE_WIDTH = 160.0f;
    const float NAME_PLATE_HEIGHT = 46.0f;
    const float NAME_SCALE = 0.9f;

    // 画面の文字
    const wchar_t* GOAL_TEXT = L"屋台の店主に話しかけよう";
    const float GOAL_Y = 420.0f;                 // 文字の上はし(上の「残り時間」とかさならないように)
    const wchar_t* TALK_PROMPT_TEXT = L"クリック / Aボタン で話しかける";
    const float TALK_PROMPT_Y = -150.0f;
    const float TALK_PROMPT_SCALE = 1.1f;
    const Vector4 GOLD_COLOR(1.0f, 0.85f, 0.3f, 1.0f);
    const Vector4 BLACK_COLOR(0.0f, 0.0f, 0.0f, 1.0f);
    const float EDGE_SIZE = 3.0f;
    const float BLINK_SPEED = 1.2f;              // 1秒に何回点滅するか

    // 画面を暗くする時間(秒)
    const float FADE_TIME = 0.35f;

    // 1フレームの時間
    const float DELTA_TIME = 1.0f / 60.0f;

    // 文字の大きさ(大きさ1の時)。半角1文字 ≒ 22、全角1文字 ≒ 44
    float EstimateWidth(const wchar_t* text)
    {
        float width = 0.0f;
        for (const wchar_t* c = text; *c != L'\0'; c++)
        {
            width += (*c < 0x100) ? 22.0f : 44.0f;
        }
        return width;
    }

    // 文字の色に透明度を掛ける(文字の描画は色と透明度を掛け合わせた値を使うため)
    Vector4 Premultiply(const Vector4& color, float alpha)
    {
        float a = color.w * alpha;
        return Vector4(color.x * a, color.y * a, color.z * a, a);
    }

    // 白い画像を広げて、色を付けた四角にする
    void SetupBox(SpriteRender& sprite, float width, float height, const Vector3& pos, const Vector4& color)
    {
        sprite.Init("Assets/sprite/white.DDS", width, height);
        sprite.SetPivot(Vector2(0.5f, 0.5f));
        sprite.SetPosition(pos);
        sprite.SetMulColor(color);
        sprite.Update();
    }

    // 文字を、画面の横の真ん中に置く
    void SetupFontCenter(FontRender& font, const wchar_t* text, float top, float scale)
    {
        font.SetText(text);
        font.SetScale(scale);
        font.SetPosition(Vector3(-EstimateWidth(text) * scale * 0.5f, top, 0.0f));
    }

    // 「ピッ」と鳴らす文字か(空白・改行・句読点・かっこでは鳴らさない = しゃべりに間ができる)
    bool IsVoicedChar(wchar_t c)
    {
        return wcschr(L" \n　、。！？「」・", c) == nullptr;
    }

    // 会話を進める入力(クリック、エンター、コントローラーのA)
    bool IsTalkTrigger()
    {
        return GameInput::IsClickTrigger() || GameInput::IsMenuDecideTrigger() || g_pad[0]->IsTrigger(enButtonA);
    }
}

Shopkeeper::~Shopkeeper()
{
    // 途中で消された時も、歩けるまま・試し打ちのままにならないようにする
    GameSettings::SetFreeWalk(false);
    GameSettings::SetPractice(false);
}

bool Shopkeeper::Start()
{
    m_player = FindGO<Player>("player");
    m_camera = FindGO<GameCamera>("gamecamera");

    // ---- 店主のモデル(灰色の、丸い頭 + 釣り鐘形の体の人形) ----
    //  Game/MapGen/make_shopkeeper_figure.py で作る(形や色を変える時はそこをいじって作り直す)
    //  ※屋台と同じ作り方なので、読み方も屋台と同じ(Z-up)
    m_model.Init("Assets/modelData/shopkeeper_figure.tkm");
    m_model.SetPosition(SHOPKEEPER_POS);
    Quaternion rot;
    rot.SetRotationDegY(SHOPKEEPER_ANGLE);
    m_model.SetRotation(rot);
    m_model.SetScale(Vector3(SHOPKEEPER_SCALE, SHOPKEEPER_SCALE, SHOPKEEPER_SCALE));
    m_model.Update();

    // ---- 画面の文字 ----
    SetupFontCenter(m_goalFont, GOAL_TEXT, GOAL_Y, 1.0f);
    m_goalFont.SetColor(GOLD_COLOR);
    m_goalFont.SetShadowParam(true, EDGE_SIZE, BLACK_COLOR);

    SetupFontCenter(m_talkPromptFont, TALK_PROMPT_TEXT, TALK_PROMPT_Y, TALK_PROMPT_SCALE);

    // ※「▼」は myfile.spritefont に無い(無い文字を出すと abort する)ので、全角の「Ｖ」で代わりにする
    m_headMarkFont.SetText(L"Ｖ");
    m_headMarkFont.SetScale(1.2f);
    m_headMarkFont.SetColor(GOLD_COLOR);
    m_headMarkFont.SetShadowParam(true, EDGE_SIZE, BLACK_COLOR);

    // ---- 会話の箱 ----
    SetupBox(m_boxFrame, BOX_WIDTH + BOX_EDGE * 2.0f, BOX_HEIGHT + BOX_EDGE * 2.0f,
        Vector3(0.0f, BOX_Y, 0.0f), BOX_EDGE_COLOR);
    SetupBox(m_boxBack, BOX_WIDTH, BOX_HEIGHT, Vector3(0.0f, BOX_Y, 0.0f), BOX_BACK_COLOR);

    // 名前の札(箱の左上に、少しはみ出して置く)
    const float plateX = -BOX_WIDTH * 0.5f + 110.0f;
    const float plateY = BOX_Y + BOX_HEIGHT * 0.5f + 10.0f;
    SetupBox(m_namePlate, NAME_PLATE_WIDTH, NAME_PLATE_HEIGHT, Vector3(plateX, plateY, 0.0f), NAME_PLATE_COLOR);
    m_nameFont.SetText(L"店主");
    m_nameFont.SetScale(NAME_SCALE);
    m_nameFont.SetPosition(Vector3(plateX - EstimateWidth(L"店主") * NAME_SCALE * 0.5f, plateY + 20.0f, 0.0f));
    m_nameFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));

    // 会話の文(箱の左上から)
    m_textFont.SetScale(TEXT_SCALE);
    m_textFont.SetPosition(Vector3(-BOX_WIDTH * 0.5f + 50.0f, BOX_Y + BOX_HEIGHT * 0.5f - 40.0f, 0.0f));
    m_textFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    m_textFont.SetShadowParam(true, 2.0f, BLACK_COLOR);

    // 「Tab / Yボタン：スキップ」(箱の右上の外がわ)
    SetupFontCenter(m_skipFont, SKIP_TEXT, BOX_Y + BOX_HEIGHT * 0.5f + 38.0f, SKIP_SCALE);
    m_skipFont.SetPosition(Vector3(BOX_WIDTH * 0.5f - EstimateWidth(SKIP_TEXT) * SKIP_SCALE, BOX_Y + BOX_HEIGHT * 0.5f + 38.0f, 0.0f));
    m_skipFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    m_skipFont.SetShadowParam(true, 2.0f, BLACK_COLOR);

    // 今回の会話(「神業」の時は、最後の文の前に紫の凧の説明を入れる)
    m_lines.assign(LINES, LINES + LINE_NUM);
    if (GameSettings::IsGod())
    {
        m_lines.insert(m_lines.end() - 1, GOD_LINES, GOD_LINES + sizeof(GOD_LINES) / sizeof(GOD_LINES[0]));
    }

    // 「▼」(箱の右下)
    m_nextFont.SetText(L"Ｖ");    // 「▼」はフォントに無いので代わり
    m_nextFont.SetScale(0.8f);
    m_nextFont.SetPosition(Vector3(BOX_WIDTH * 0.5f - 60.0f, BOX_Y - BOX_HEIGHT * 0.5f + 55.0f, 0.0f));

    // ---- 試し打ちするかの答え(会話の箱の中、下のほうに横にならべる) ----
    const float choiceCenterY = CHOICE_Y - 44.0f * CHOICE_SCALE * 0.5f;   // 文字の高さのまん中
    SetupBox(m_choiceCursor, CHOICE_CURSOR_WIDTH, CHOICE_CURSOR_HEIGHT,
        Vector3(CHOICE_X[0], choiceCenterY, 0.0f), CHOICE_CURSOR_COLOR);
    for (FontRender& font : m_choiceFonts)
    {
        font.SetScale(CHOICE_SCALE);
        font.SetShadowParam(true, 2.0f, BLACK_COLOR);
    }
    SetChoiceTexts(CHOICE_TEXTS[0], CHOICE_TEXTS[1]);
    // 操作の案内
    m_choiceGuide.Init(CHOICE_GUIDE_TEXTURE, CHOICE_GUIDE_WIDTH, CHOICE_GUIDE_HEIGHT);
    m_choiceGuide.SetPivot(Vector2(0.5f, 0.5f));
    m_choiceGuide.SetPosition(Vector3(0.0f, CHOICE_GUIDE_Y, 0.0f));
    m_choiceGuide.Update();

    // ---- 試し打ち中の案内(画面の上) ----
    m_practiceFont.SetColor(GOLD_COLOR);
    m_practiceFont.SetShadowParam(true, EDGE_SIZE, BLACK_COLOR);
    SetupFontCenter(m_practiceSkipFont, PRACTICE_SKIP_TEXT, PRACTICE_SKIP_Y, 0.75f);
    m_practiceSkipFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    m_practiceSkipFont.SetShadowParam(true, 2.0f, BLACK_COLOR);

    // ---- 黒い幕 ----
    SetupBox(m_fade, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT, Vector3::Zero, Vector4(0.0f, 0.0f, 0.0f, 0.0f));

    return true;
}

void Shopkeeper::BeginIntro()
{
    if (m_state != enState_Wait)
    {
        return;
    }
    // 店の外を歩けるようにする(凧や時間は止めたまま)
    m_state = enState_Walk;
    GameSettings::SetFreeWalk(true);
}

void Shopkeeper::Update()
{
    // 設定画面が開いている間は止める
    if (GameSettings::IsMenuOpen())
    {
        return;
    }

    m_blinkTimer += DELTA_TIME;
    UpdateModelMotion();

    switch (m_state)
    {
    case enState_Walk:
        UpdateWalk();
        break;
    case enState_Talk:
        UpdateTalk();
        break;
    case enState_Choice:
        UpdateChoice();
        break;
    case enState_FadeOut:
    case enState_FadeIn:
    case enState_PracticeFadeOut:
    case enState_PracticeFadeIn:
        UpdateFade();
        break;
    case enState_Practice:
        UpdatePractice();
        break;
    case enState_PracticeConfirm:
        UpdatePracticeConfirm();
        break;
    case enState_PracticeFree:
        UpdatePracticeFree();
        break;
    case enState_PracticeEnd:
        UpdatePracticeEnd();
        break;
    default:
        break;
    }

    UpdateHeadMark();
}

void Shopkeeper::UpdateModelMotion()
{
    // 息をしているように、ゆっくり縦にのび縮み(足元は動かさない)
    const float breath = sinf(m_blinkTimer * BREATH_SPEED * 6.2832f) * BREATH_AMOUNT;
    const float sx = SHOPKEEPER_SCALE * (1.0f - breath * 0.5f);
    const float sy = SHOPKEEPER_SCALE * (1.0f + breath);
    m_model.SetScale(Vector3(sx, sy, sx));

    // しゃべっている間(文字が出ている間)は、小さくはねる
    Vector3 pos = SHOPKEEPER_POS;
    if (m_state == enState_Talk && m_shownChars < (float)wcslen(m_lines[m_lineIndex]))
    {
        pos.y += fabsf(sinf(m_blinkTimer * TALK_BOUNCE_SPEED * 3.1416f)) * TALK_BOUNCE_HEIGHT;
    }
    m_model.SetPosition(pos);
    m_model.Update();
}

bool Shopkeeper::IsNear() const
{
    if (m_player == nullptr)
    {
        return false;
    }
    Vector3 diff = m_player->GetPosition() - SHOPKEEPER_POS;
    diff.y = 0.0f;
    return diff.Length() < TALK_DISTANCE;
}

void Shopkeeper::UpdateWalk()
{
    m_isNear = IsNear();

    // 「クリックで話しかける」を点滅させる
    float blink = 0.6f + 0.4f * cosf(m_blinkTimer * BLINK_SPEED * 6.2832f);
    m_talkPromptFont.SetColor(Premultiply(GOLD_COLOR, blink));
    m_talkPromptFont.SetShadowParam(true, EDGE_SIZE, Premultiply(BLACK_COLOR, blink));

    if (m_isNear && IsTalkTrigger())
    {
        // 会話を始める(会話中は歩けない)
        m_state = enState_Talk;
        GameSettings::SetFreeWalk(false);
        SetLine(0);
    }
}

void Shopkeeper::SetLine(int index)
{
    m_lineIndex = index;
    m_shownChars = 0.0f;
    m_talkSoundTimer = 0.0f;
    m_textBuffer[0] = L'\0';
    m_textFont.SetText(m_textBuffer);
}

void Shopkeeper::UpdateTalk()
{
    TurnCameraToShopkeeper();

    const wchar_t* line = m_lines[m_lineIndex];
    const int length = (int)wcslen(line);
    const bool isAllShown = (m_shownChars >= (float)length);

    // Tab / Yボタン: 会話をとばして、おしまいへ
    if (GameInput::IsSkipTrigger() || GameInput::IsPadTrigger(enButtonY))
    {
        FinishTalk();
        return;
    }

    if (IsTalkTrigger())
    {
        if (isAllShown == false)
        {
            // 文の途中なら、残りを全部出す
            m_shownChars = (float)length;
        }
        else if (m_lineIndex + 1 < (int)m_lines.size())
        {
            // 次の文へ
            SetLine(m_lineIndex + 1);
            return;
        }
        else
        {
            FinishTalk();
            return;
        }
    }
    else if (isAllShown == false)
    {
        // 1文字ずつ出す
        AdvanceText(line);
    }
    ShowText(line);

    // 文を全部出したら、右下の「▼」を点滅させる
    float blink = 0.5f + 0.5f * cosf(m_blinkTimer * 2.0f * 6.2832f);
    m_nextFont.SetColor(Premultiply(GOLD_COLOR, blink));
}

void Shopkeeper::FinishTalk()
{
    if (GameSettings::GetDifficulty() != GameSettings::enDifficultyEasy)
    {
        // 会話おしまい。「難しい」「神業」は、なれた人向けなので試し打ち(チュートリアル)は聞かずに本番へ
        m_isPractice = false;
        if (m_player != nullptr)
        {
            m_player->GivePaddle();   // 店主から羽子板を受け取る
        }
        m_state = enState_FadeOut;   // 画面を暗くして、崖の前へ
        return;
    }
    // 会話おしまい。試し打ちしていくか聞く
    m_state = enState_Choice;
    SetBoxText(CHOICE_QUESTION);
    SetChoiceTexts(CHOICE_TEXTS[0], CHOICE_TEXTS[1]);
    SetChoice(0);
    m_isStickNeutral = false;   // 会話中にスティックを倒していても、すぐには動かさない
}

void Shopkeeper::SetBoxText(const wchar_t* text)
{
    m_boxText = text;
    m_shownChars = 0.0f;
    m_talkSoundTimer = 0.0f;
    ShowText(text);
}

void Shopkeeper::AdvanceText(const wchar_t* text)
{
    m_talkSoundTimer -= DELTA_TIME;
    const int length = (int)wcslen(text);
    const int prevCount = (int)m_shownChars;
    if (prevCount >= length)
    {
        return;
    }
    m_shownChars += CHAR_SPEED * DELTA_TIME;

    // 新しく出た文字に合わせて鳴らす
    const int count = min((int)m_shownChars, length);
    for (int i = prevCount; i < count; i++)
    {
        if (m_talkSoundTimer <= 0.0f && IsVoicedChar(text[i]))
        {
            UiSound::Play(UiSound::enTalk);
            m_talkSoundTimer = TALK_SOUND_INTERVAL;
        }
    }
}

void Shopkeeper::ShowText(const wchar_t* text)
{
    const int count = min((int)m_shownChars, (int)wcslen(text));
    wcsncpy_s(m_textBuffer, text, count);
    m_textFont.SetText(m_textBuffer);
}

void Shopkeeper::SetChoiceTexts(const wchar_t* left, const wchar_t* right)
{
    m_choiceTexts[0] = left;
    m_choiceTexts[1] = right;
    for (int i = 0; i < CHOICE_NUM; i++)
    {
        m_choiceFonts[i].SetText(m_choiceTexts[i]);
        m_choiceFonts[i].SetPosition(Vector3(CHOICE_X[i] - EstimateWidth(m_choiceTexts[i]) * CHOICE_SCALE * 0.5f, CHOICE_Y, 0.0f));
    }
}

void Shopkeeper::SetChoice(int index)
{
    m_choice = index;
    for (int i = 0; i < CHOICE_NUM; i++)
    {
        m_choiceFonts[i].SetColor(i == m_choice ? GOLD_COLOR : CHOICE_OFF_COLOR);
    }
    Vector3 pos = m_choiceCursor.GetPosition();
    pos.x = CHOICE_X[m_choice];
    m_choiceCursor.SetPosition(pos);
    m_choiceCursor.Update();
}

void Shopkeeper::UpdateChoice()
{
    TurnCameraToShopkeeper();
    AdvanceText(m_boxText);
    ShowText(m_boxText);
    UpdateChoiceInput();

    if (IsTalkTrigger())
    {
        UiSound::Play(UiSound::enDecide);
        // 店主から羽子板を受け取る(画面の下から持ち上がる)
        m_isPractice = (m_choice == 0);
        if (m_player != nullptr)
        {
            m_player->GivePaddle();
        }
        // 画面を暗くして、崖の前へ
        m_state = enState_FadeOut;
    }
}

void Shopkeeper::UpdateChoiceInput()
{
    // 左右でえらぶ(← → / A D、コントローラーは十字キーか左スティック)
    const int prevChoice = m_choice;
    const float stickX = g_pad[0]->GetLStickXF();
    const bool stickLeft = m_isStickNeutral && stickX < -STICK_THRESHOLD;
    const bool stickRight = m_isStickNeutral && stickX > STICK_THRESHOLD;
    m_isStickNeutral = fabsf(stickX) < STICK_THRESHOLD;

    if (GameInput::IsMenuLeftPress() || GameInput::IsPadTrigger(enButtonLeft) || stickLeft)
    {
        SetChoice(0);
    }
    else if (GameInput::IsMenuRightPress() || GameInput::IsPadTrigger(enButtonRight) || stickRight)
    {
        SetChoice(1);
    }

    // 押しっぱなしの間は鳴らさず、答えが変わった時だけ鳴らす
    if (m_choice != prevChoice)
    {
        UiSound::Play(UiSound::enMove);
    }
}

void Shopkeeper::UpdatePractice()
{
    // Enter / Y ボタンで、とちゅうでも「チュートリアルを終えますか？」
    if (GameInput::IsMenuDecideTrigger() || GameInput::IsPadTrigger(enButtonY))
    {
        UiSound::Play(UiSound::enDecide);
        OpenPracticeConfirm(false);
        return;
    }

    // 落とした数(ゲームが始まった時に 0 にしてあるので、そのまま練習で落とした数になる)
    int count = Enemy::GetDefeatedCount();
    if (count >= PRACTICE_GOAL)
    {
        OpenPracticeConfirm(true);
        return;
    }
    wchar_t text[64];
    swprintf_s(text, L"試し打ち　凧を%dつ落としてみよう　%d / %d", PRACTICE_GOAL, count, PRACTICE_GOAL);
    SetupFontCenter(m_practiceFont, text, PRACTICE_TEXT_Y, 1.0f);
}

void Shopkeeper::OpenPracticeConfirm(bool isGoal)
{
    // 聞いている間はゲームを止める(スタート待ち + 試し打ちでない = 止まる)
    GameSettings::SetPractice(false);
    m_state = enState_PracticeConfirm;
    SetBoxText(isGoal ? PRACTICE_CONFIRM_GOAL_TEXT : PRACTICE_CONFIRM_TEXT);
    SetChoiceTexts(CONFIRM_TEXTS[0], CONFIRM_TEXTS[1]);
    SetChoice(0);               // 最初は「はい」
    m_isStickNeutral = false;   // 倒しっぱなしのスティックで、すぐには動かさない
}

void Shopkeeper::UpdatePracticeConfirm()
{
    AdvanceText(m_boxText);
    ShowText(m_boxText);
    UpdateChoiceInput();
    if (IsTalkTrigger() == false)
    {
        return;
    }
    if (m_choice == 0)
    {
        UiSound::Play(UiSound::enDecide);
        // はい: 暗くしてから、最初の状態に戻して本番へ
        m_state = enState_PracticeFadeOut;
    }
    else
    {
        UiSound::Play(UiSound::enCancel);
        // いいえ: そのまま自由に試し打ち。本番は店主に話しかけてから
        m_state = enState_PracticeFree;
        GameSettings::SetPractice(true);
        SetupFontCenter(m_practiceFont, PRACTICE_FREE_TEXT, PRACTICE_TEXT_Y, 0.9f);
    }
}

void Shopkeeper::UpdatePracticeFree()
{
    m_isNear = IsNear();

    // 「クリックで話しかける」を点滅させる(話しかける前と同じ)
    float blink = 0.6f + 0.4f * cosf(m_blinkTimer * BLINK_SPEED * 6.2832f);
    m_talkPromptFont.SetColor(Premultiply(GOLD_COLOR, blink));
    m_talkPromptFont.SetShadowParam(true, EDGE_SIZE, Premultiply(BLACK_COLOR, blink));

    if (m_isNear && IsTalkTrigger())
    {
        // 店主のひとことを出して、本番へ(しゃべっている間はゲームを止める)
        GameSettings::SetPractice(false);
        m_state = enState_PracticeEnd;
        m_practiceEndTimer = PRACTICE_END_TIME;
        SetBoxText(PRACTICE_START_TEXT);
    }
}

void Shopkeeper::UpdatePracticeEnd()
{
    TurnCameraToShopkeeper();
    AdvanceText(m_boxText);
    ShowText(m_boxText);
    // 店主のひとことを少し出してから、暗くして本番へ
    m_practiceEndTimer -= DELTA_TIME;
    if (m_practiceEndTimer <= 0.0f)
    {
        m_state = enState_PracticeFadeOut;
    }
}

void Shopkeeper::EndPractice()
{
    // 練習で取った点・撃墜数・能力を消して、本番の前の状態に戻す
    //  (画面が真っ暗な間に呼ぶ。ここからはゲームが止まる = スタート待ち)
    GameSettings::SetPractice(false);
    Enemy::ResetDefeatedCount();
    Enemy::ResetAbilityFlag();
    if (m_player != nullptr)
    {
        m_player->ResetAfterPractice();
    }
    // 立ち位置と向き、凧の位置も、ゲームが始まった時と同じにする
    WarpToPlayPosition();
    Game* game = FindGO<Game>("game");
    if (game != nullptr)
    {
        game->ResetEnemies(Game::ENEMY_NUM);
    }
}

void Shopkeeper::TurnCameraToShopkeeper()
{
    if (m_player == nullptr || m_camera == nullptr)
    {
        return;
    }
    // 目(プレイヤーの位置 + 80)から、店主の顔へ
    Vector3 eye = m_player->GetPosition();
    eye.y += 80.0f;
    Vector3 face = SHOPKEEPER_POS;
    face.y += FACE_HEIGHT;
    Vector3 target = face - eye;
    target.Normalize();

    Vector3 look = m_camera->GetLookDirection();
    look += (target - look) * TURN_FOLLOW;
    look.Normalize();
    m_camera->SetLookDirection(look);
}

void Shopkeeper::WarpToPlayPosition()
{
    // 崖の前(ゲームをする所)へ移動して、谷のほう(-X)を向く
    if (m_player != nullptr)
    {
        m_player->WarpToPlayPosition();
    }
    if (m_camera != nullptr)
    {
        m_camera->SetLookDirection(Vector3(-1.0f, 0.0f, 0.0f));
    }
    // 屋台の屋根の下(暗い)から、明るい谷を見る所へ急に変わるので、
    // 明るさの自動調整(明暗順応)をすぐに合わせる(合わせないと、しばらく白飛びして見える)
    //  画面が真っ暗な間に呼ぶので、明るくなっていく間もすぐ合わせ続けるよう、少し長めにする
    g_renderingEngine->NotifyChangeScene(FADE_TIME + 0.5f);
}

void Shopkeeper::UpdateFade()
{
    const bool isFadeOut = (m_state == enState_FadeOut || m_state == enState_PracticeFadeOut);
    if (isFadeOut)
    {
        m_fadeAlpha += DELTA_TIME / FADE_TIME;
        if (m_fadeAlpha >= 1.0f)
        {
            m_fadeAlpha = 1.0f;
            // ---- 真っ暗な間に、することをする ----
            if (m_state == enState_FadeOut)
            {
                // 店主との会話のあと: 崖の前へ移動する
                WarpToPlayPosition();
                if (m_isPractice)
                {
                    // 試し打ち用に、凧を少なめに出しなおす
                    Game* game = FindGO<Game>("game");
                    if (game != nullptr)
                    {
                        game->ResetEnemies(Game::PRACTICE_ENEMY_NUM);
                    }
                }
                m_state = enState_FadeIn;
            }
            else
            {
                // 試し打ちのあと: 記録と凧の位置を、最初の状態に戻す
                EndPractice();
                m_state = enState_PracticeFadeIn;
            }
        }
    }
    else
    {
        m_fadeAlpha -= DELTA_TIME / FADE_TIME;
        if (m_fadeAlpha <= 0.0f)
        {
            m_fadeAlpha = 0.0f;
            if (m_state == enState_FadeIn && m_isPractice)
            {
                // 試し打ちを始める(スタート待ちのままだが、プレイヤー・凧・弾は動く)
                m_state = enState_Practice;
                GameSettings::SetPractice(true);
                UpdatePractice();   // 案内の文字を作っておく
            }
            else
            {
                // おしまい(Loading が「3・2・1・スタート！」を始める)
                m_state = enState_Finished;
            }
        }
    }
    SetFade(m_fadeAlpha);
}

void Shopkeeper::SetFade(float alpha)
{
    m_fade.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, alpha));
    m_fade.Update();
}

void Shopkeeper::UpdateHeadMark()
{
    // 話しかける前(と、自由に試し打ち中)だけ、店主の頭の上で上下にゆれる「▼」を出す
    m_isHeadMarkVisible = false;
    if (m_state != enState_Walk && m_state != enState_PracticeFree)
    {
        return;
    }
    Vector3 pos = SHOPKEEPER_POS;
    pos.y += HEAD_MARK_HEIGHT + 6.0f * sinf(m_blinkTimer * 4.0f);

    // カメラの後ろにある時は出さない
    Vector3 toPos = pos - g_camera3D->GetPosition();
    if (toPos.Dot(g_camera3D->GetForward()) <= 1.0f)
    {
        return;
    }
    Vector2 screenPos;
    g_camera3D->CalcScreenPositionFromWorldPosition(screenPos, pos);
    // 文字の位置は左上なので、「▼」の真ん中が screenPos に来るようにずらす
    const float half = 44.0f * 1.2f * 0.5f;
    m_headMarkFont.SetPosition(Vector3(screenPos.x - half, screenPos.y + half, 0.0f));
    m_isHeadMarkVisible = true;
}

void Shopkeeper::Render(RenderContext& rc)
{
    m_model.Draw(rc);

    if (m_state == enState_Walk)
    {
        if (m_isHeadMarkVisible)
        {
            m_headMarkFont.Draw(rc);
        }
        m_goalFont.Draw(rc);
        if (m_isNear)
        {
            m_talkPromptFont.Draw(rc);
        }
    }

    // 自由に試し打ち中: 店主の頭の上の「▼」と、近くにいる時の「クリックで話しかける」
    if (m_state == enState_PracticeFree)
    {
        if (m_isHeadMarkVisible)
        {
            m_headMarkFont.Draw(rc);
        }
        if (m_isNear)
        {
            m_talkPromptFont.Draw(rc);
        }
    }

    // 会話の箱(会話中・答えをえらぶ間・試し打ちを終えるかの確認・試し打ちおしまいのひとこと)
    const bool isChoosing = (m_state == enState_Choice || m_state == enState_PracticeConfirm);
    if (m_state == enState_Talk || isChoosing || m_state == enState_PracticeEnd)
    {
        m_boxFrame.Draw(rc);
        m_boxBack.Draw(rc);
        m_namePlate.Draw(rc);
        m_nameFont.Draw(rc);
        m_textFont.Draw(rc);
    }
    if (m_state == enState_Talk && m_shownChars >= (float)wcslen(m_lines[m_lineIndex]))
    {
        m_nextFont.Draw(rc);
    }
    if (m_state == enState_Talk)
    {
        m_skipFont.Draw(rc);
    }
    if (isChoosing)
    {
        m_choiceCursor.Draw(rc);
        for (FontRender& font : m_choiceFonts)
        {
            font.Draw(rc);
        }
        m_choiceGuide.Draw(rc);
    }

    // 試し打ち中の案内
    if (m_state == enState_Practice)
    {
        m_practiceFont.Draw(rc);
        m_practiceSkipFont.Draw(rc);
    }
    else if (m_state == enState_PracticeFree)
    {
        m_practiceFont.Draw(rc);   // 「自由に試し打ち中　本番は、屋台の店主に話しかけてね」
    }

    if (m_fadeAlpha > 0.0f)
    {
        m_fade.Draw(rc);
    }
}

bool Shopkeeper::IsWaitingFirstTalk()
{
    const Shopkeeper* shopkeeper = FindGO<Shopkeeper>("shopkeeper");
    return shopkeeper != nullptr && shopkeeper->IsBeforeTalk();
}

bool Shopkeeper::CanOpenSettings()
{
    const Shopkeeper* shopkeeper = FindGO<Shopkeeper>("shopkeeper");
    if (shopkeeper == nullptr)
    {
        return false;
    }
    switch (shopkeeper->m_state)
    {
    case enState_Walk:
    case enState_Talk:
    case enState_Choice:
    case enState_Practice:
    case enState_PracticeConfirm:
    case enState_PracticeFree:
    case enState_PracticeEnd:
        return true;
    default:
        return false;
    }
}
