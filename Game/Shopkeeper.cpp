#include "stdafx.h"
#include "Shopkeeper.h"
#include "Player.h"
#include "GameCamera.h"
#include "GameSettings.h"
#include "Input.h"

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
        L"金色の凧を落とすと、\nしばらく羽根が連射できるぞ。",
        L"時間は3分。最後には大きな凧も出てくるから、\n気をつけな！",
        L"さあ、崖のふちで谷をねらっておくれ。\nいっちょ、たのむよ！",
    };
    const int   LINE_NUM = sizeof(LINES) / sizeof(LINES[0]);
    const float CHAR_SPEED = 40.0f;              // 1秒に出す文字の数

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
    const float GOAL_Y = 440.0f;                 // 文字の上はし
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

    // 会話を進める入力(クリック、エンター、コントローラーのA)
    bool IsTalkTrigger()
    {
        return GameInput::IsClickTrigger() || GameInput::IsMenuDecideTrigger() || g_pad[0]->IsTrigger(enButtonA);
    }
}

Shopkeeper::~Shopkeeper()
{
    // 途中で消された時も、歩けるままにならないようにする
    GameSettings::SetFreeWalk(false);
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

    // 「▼」(箱の右下)
    m_nextFont.SetText(L"Ｖ");    // 「▼」はフォントに無いので代わり
    m_nextFont.SetScale(0.8f);
    m_nextFont.SetPosition(Vector3(BOX_WIDTH * 0.5f - 60.0f, BOX_Y - BOX_HEIGHT * 0.5f + 55.0f, 0.0f));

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
    case enState_FadeOut:
    case enState_FadeIn:
        UpdateFade();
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
    if (m_state == enState_Talk && m_shownChars < (float)wcslen(LINES[m_lineIndex]))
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
    m_textBuffer[0] = L'\0';
    m_textFont.SetText(m_textBuffer);
}

void Shopkeeper::UpdateTalk()
{
    TurnCameraToShopkeeper();

    const wchar_t* line = LINES[m_lineIndex];
    const int length = (int)wcslen(line);
    const bool isAllShown = (m_shownChars >= (float)length);

    if (IsTalkTrigger())
    {
        if (isAllShown == false)
        {
            // 文の途中なら、残りを全部出す
            m_shownChars = (float)length;
        }
        else if (m_lineIndex + 1 < LINE_NUM)
        {
            // 次の文へ
            SetLine(m_lineIndex + 1);
            return;
        }
        else
        {
            // 会話おしまい。店主から羽子板を受け取る(画面の下から持ち上がる)
            if (m_player != nullptr)
            {
                m_player->GivePaddle();
            }
            // 画面を暗くして、崖の前へ
            m_state = enState_FadeOut;
            return;
        }
    }
    else if (isAllShown == false)
    {
        // 1文字ずつ出す
        m_shownChars += CHAR_SPEED * DELTA_TIME;
    }

    int count = (int)m_shownChars;
    if (count > length) { count = length; }
    wcsncpy_s(m_textBuffer, line, count);
    m_textFont.SetText(m_textBuffer);

    // 文を全部出したら、右下の「▼」を点滅させる
    float blink = 0.5f + 0.5f * cosf(m_blinkTimer * 2.0f * 6.2832f);
    m_nextFont.SetColor(Premultiply(GOLD_COLOR, blink));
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

void Shopkeeper::UpdateFade()
{
    if (m_state == enState_FadeOut)
    {
        m_fadeAlpha += DELTA_TIME / FADE_TIME;
        if (m_fadeAlpha >= 1.0f)
        {
            m_fadeAlpha = 1.0f;
            // 真っ暗な間に、崖の前(ゲームをする所)へ移動して、谷のほう(-X)を向く
            if (m_player != nullptr)
            {
                m_player->WarpToPlayPosition();
            }
            if (m_camera != nullptr)
            {
                m_camera->SetLookDirection(Vector3(-1.0f, 0.0f, 0.0f));
            }
            m_state = enState_FadeIn;
        }
    }
    else
    {
        m_fadeAlpha -= DELTA_TIME / FADE_TIME;
        if (m_fadeAlpha <= 0.0f)
        {
            m_fadeAlpha = 0.0f;
            m_state = enState_Finished;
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
    // 話しかける前だけ、店主の頭の上で上下にゆれる「▼」を出す
    m_isHeadMarkVisible = false;
    if (m_state != enState_Walk)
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

    if (m_state == enState_Talk)
    {
        m_boxFrame.Draw(rc);
        m_boxBack.Draw(rc);
        m_namePlate.Draw(rc);
        m_nameFont.Draw(rc);
        m_textFont.Draw(rc);
        if (m_shownChars >= (float)wcslen(LINES[m_lineIndex]))
        {
            m_nextFont.Draw(rc);
        }
    }

    if (m_fadeAlpha > 0.0f)
    {
        m_fade.Draw(rc);
    }
}
