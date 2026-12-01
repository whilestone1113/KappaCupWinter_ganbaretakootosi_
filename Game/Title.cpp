#include "stdafx.h"
#include "Title.h"
#include "Loading.h"
#include "Input.h"
#include "GameSettings.h"
#include "SettingsMenu.h"

namespace
{
    // 文字の幅(大きさ1の時)。半角1文字 ≒ 22、全角1文字 ≒ 44
    float EstimateWidth(const wchar_t* text)
    {
        float width = 0.0f;
        for (const wchar_t* c = text; *c != 0; c++)
        {
            width += (*c < 0x100) ? 22.0f : 44.0f;
        }
        return width;
    }

    // 文字の真ん中が x になるように置く(位置は文字の左上)
    void SetCenter(FontRender& font, const wchar_t* text, float x, float y, float scale)
    {
        font.SetText(text);
        font.SetScale(scale);
        font.SetPosition(Vector3(x - EstimateWidth(text) * scale * 0.5f, y, 0.0f));
    }

    // ---- 難易度えらびの見た目 ----
    const wchar_t* EASY_TEXT = L"かんたん";
    const wchar_t* HARD_TEXT = L"難しい";
    const float DIFFICULTY_Y = -20.0f;           // 「かんたん」「難しい」の高さ(文字の上)
    const float EASY_X = -230.0f;                // 「かんたん」の真ん中
    const float HARD_X = 230.0f;                 // 「難しい」の真ん中
    const float SELECTED_SCALE = 1.5f;           // えらんでいる方の大きさ
    const float UNSELECTED_SCALE = 1.1f;         // えらんでいない方の大きさ
    const Vector4 SELECTED_COLOR(1.0f, 0.85f, 0.3f, 1.0f);      // 黄色
    const Vector4 UNSELECTED_COLOR(0.45f, 0.47f, 0.52f, 1.0f);  // 灰色
    const float MOUSE_HIT_HALF_W = 190.0f;       // マウスを乗せた時にえらぶ範囲(横の半分)
    const float STICK_THRESHOLD = 0.5f;          // スティックをこれ以上倒したら、左右とみなす
}

bool Title::Start()
{
    // 効果音の登録と設定の読み込みは、最初の1回だけ行う
    static bool s_soundRegistered = false;
    if (s_soundRegistered == false)
    {
        g_soundEngine->ResistWaveFileBank(0, "Assets/sound_model/oto.wav");
        g_soundEngine->ResistWaveFileBank(10, "Assets/tako_model/kami.wav");
        GameSettings::Load();
        s_soundRegistered = true;
    }

    m_titleFont.SetText(L"TITLE");                              // ゲーム名に変えてください
    m_titleFont.SetPosition(Vector3(-150.0f, 100.0f, 0.0f));
    m_titleFont.SetScale(3.0f);

    m_guideFont.SetText(L"PRESS A BUTTON / CLICK");
    m_guideFont.SetPosition(Vector3(-290.0f, -200.0f, 0.0f));   // 文字の幅(484×1.2)の半分だけ左へ
    m_guideFont.SetScale(1.2f);

    m_settingsGuideFont.SetText(L"ESC / START : 設定");
    m_settingsGuideFont.SetPosition(Vector3(-165.0f, -350.0f, 0.0f));   // 文字の幅(約412×0.8)の半分だけ左へ
    m_settingsGuideFont.SetScale(0.8f);
    m_settingsGuideFont.SetColor(Vector4(0.75f, 0.8f, 0.9f, 1.0f));

    // 難易度えらび(前にえらんだ方を、最初からえらんでおく)
    SetCenter(m_selectGuideFont, L"A D / 十字キー : 難易度をえらぶ", 0.0f, -290.0f, 0.8f);
    m_selectGuideFont.SetColor(Vector4(0.75f, 0.8f, 0.9f, 1.0f));
    ApplyDifficultyLook();

    return true;
}

void Title::Update()
{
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
    if (GameInput::GetMouseUIPosition(mouse)
        && mouse.y < DIFFICULTY_Y + 20.0f && mouse.y > DIFFICULTY_Y - 90.0f)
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

    SetCenter(m_easyFont, EASY_TEXT, EASY_X, DIFFICULTY_Y, isHard ? UNSELECTED_SCALE : SELECTED_SCALE);
    m_easyFont.SetColor(isHard ? UNSELECTED_COLOR : SELECTED_COLOR);
    SetCenter(m_hardFont, HARD_TEXT, HARD_X, DIFFICULTY_Y, isHard ? SELECTED_SCALE : UNSELECTED_SCALE);
    m_hardFont.SetColor(isHard ? SELECTED_COLOR : UNSELECTED_COLOR);

    // 説明(クリアに必要な点数など)
    wchar_t text[64];
    if (isHard)
    {
        swprintf_s(text, L"凧の動きが2倍！　クリア %d点", GameSettings::CLEAR_SCORE_HARD);
    }
    else
    {
        swprintf_s(text, L"クリア %d点", GameSettings::CLEAR_SCORE_EASY);
    }
    SetCenter(m_difficultyInfoFont, text, 0.0f, DIFFICULTY_Y - 95.0f, 0.9f);
    m_difficultyInfoFont.SetColor(Vector4(0.9f, 0.9f, 0.95f, 1.0f));
}

void Title::Render(RenderContext& rc)
{
    m_titleFont.Draw(rc);
    m_easyFont.Draw(rc);
    m_hardFont.Draw(rc);
    m_difficultyInfoFont.Draw(rc);
    m_selectGuideFont.Draw(rc);
    m_guideFont.Draw(rc);
    m_settingsGuideFont.Draw(rc);
}