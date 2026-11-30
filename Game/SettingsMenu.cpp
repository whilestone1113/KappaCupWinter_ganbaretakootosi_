#include "stdafx.h"
#include "SettingsMenu.h"
#include "GameSettings.h"
#include "Input.h"
#include "Game.h"

namespace
{
    const char* WHITE_TEXTURE = "Assets/sprite/white.DDS";

    // 優先度(ゲームの物より後に更新・描画して、一番上に出す)
    const int MENU_PRIORITY = 20;

    // ---- 配置(画面の真ん中が 0,0。右と上がプラス) ----
    const float PANEL_WIDTH = 1100.0f;
    const float PANEL_HEIGHT = 880.0f;

    const float FIRST_ROW_Y = 240.0f;     // 1行目の中心の高さ
    const float ROW_SPACE = 80.0f;        // 行の間隔
    const float BUTTON_GAP = 30.0f;       // バーの行とボタンの行の間の、追加のすき間
    const float ROW_WIDTH = 980.0f;       // 選択中の帯の幅
    const float ROW_HEIGHT = 70.0f;       // 選択中の帯の高さ

    const float LABEL_X = -460.0f;        // 項目名の左端
    const float BAR_LEFT = -60.0f;        // バーの左端
    const float BAR_WIDTH = 400.0f;       // バーの長さ
    const float BAR_HEIGHT = 14.0f;
    const float KNOB_WIDTH = 22.0f;
    const float KNOB_HEIGHT = 40.0f;
    const float VALUE_X = 370.0f;         // 数値の左端

    const float ITEM_FONT_SCALE = 0.9f;
    // 文字の位置は「左上」。文字の高さの半分くらい上にずらすと、行の中心にそろう
    const float FONT_HALF_HEIGHT = 20.0f;
    // 文字の幅(大きさ1の時)。全角1文字 ≒ 44、半角1文字 ≒ 22
    const float FULL_WIDTH_CHAR = 44.0f;

    // ---- 色 ----
    const Vector4 MENU_COLOR_BACKGROUND(0.0f, 0.0f, 0.0f, 0.6f);
    const Vector4 MENU_COLOR_PANEL(0.04f, 0.07f, 0.16f, 0.95f);
    const Vector4 MENU_COLOR_CURSOR(1.0f, 0.85f, 0.3f, 0.18f);
    const Vector4 MENU_COLOR_BAR_BACK(0.3f, 0.33f, 0.4f, 1.0f);
    const Vector4 MENU_COLOR_BAR_FILL(1.0f, 0.85f, 0.3f, 1.0f);
    const Vector4 MENU_COLOR_KNOB(1.0f, 1.0f, 1.0f, 1.0f);
    const Vector4 MENU_COLOR_TEXT(1.0f, 1.0f, 1.0f, 1.0f);
    const Vector4 MENU_COLOR_TEXT_SELECTED(1.0f, 0.85f, 0.3f, 1.0f);
    const Vector4 MENU_COLOR_GUIDE(0.75f, 0.8f, 0.9f, 1.0f);

    // ---- 値を変える幅 ----
    const float VOLUME_STEP = 0.05f;        // 5%ずつ
    const float SENSITIVITY_STEP = 0.1f;    // 0.1ずつ

    // ---- 押しっぱなしの繰り返し ----
    const float REPEAT_DELAY = 0.35f;       // 繰り返しが始まるまで(秒)
    const float REPEAT_INTERVAL = 0.06f;    // 繰り返しの間隔(秒)
    const float DELTA_TIME = 1.0f / 60.0f;

    const float STICK_THRESHOLD = 0.5f;     // 左スティックをこれ以上倒したら入力あり

    const wchar_t* ITEM_NAMES[] = {
        L"全体音量",
        L"効果音量",
        L"マウス感度",
        L"パッド感度",
        L"初期設定に戻す",
        L"タイトルへ戻る",
        L"閉じる",
    };

    float Clamp01(float v)
    {
        if (v < 0.0f) { return 0.0f; }
        if (v > 1.0f) { return 1.0f; }
        return v;
    }

    // 値を step の倍数にそろえる(小数の誤差で 0.79999 などにならないように)
    float Snap(float value, float step)
    {
        return roundf(value / step) * step;
    }

    void InitPlate(SpriteRender& sprite, float w, float h, const Vector2& pivot, const Vector4& color)
    {
        sprite.Init(WHITE_TEXTURE, w, h);
        sprite.SetPivot(pivot);
        sprite.SetMulColor(color);
    }
}

void SettingsMenu::Open()
{
    if (GameSettings::IsMenuOpen())
    {
        return;
    }
    // すぐにフラグを立てて、このフレームからゲームを止める
    GameSettings::SetMenuOpen(true);
    GameInput::SetMouseLock(false);
    NewGO<SettingsMenu>(MENU_PRIORITY, "settingsMenu");
}

bool SettingsMenu::Start()
{
    // ゲーム中に開いたか(「タイトルへ戻る」はゲーム中だけ出す)
    m_isInGame = (FindGO<Game>("game") != nullptr);

    InitPlate(m_background, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT, Vector2(0.5f, 0.5f), MENU_COLOR_BACKGROUND);
    m_background.SetPosition(Vector3::Zero);
    m_background.Update();

    InitPlate(m_panel, PANEL_WIDTH, PANEL_HEIGHT, Vector2(0.5f, 0.5f), MENU_COLOR_PANEL);
    m_panel.SetPosition(Vector3::Zero);
    m_panel.Update();

    InitPlate(m_cursor, ROW_WIDTH, ROW_HEIGHT, Vector2(0.5f, 0.5f), MENU_COLOR_CURSOR);

    for (int i = 0; i < SLIDER_NUM; i++)
    {
        float y = GetRowY(i);

        InitPlate(m_barBack[i], BAR_WIDTH, BAR_HEIGHT, Vector2(0.0f, 0.5f), MENU_COLOR_BAR_BACK);
        m_barBack[i].SetPosition(Vector3(BAR_LEFT, y, 0.0f));
        m_barBack[i].Update();

        InitPlate(m_barFill[i], BAR_WIDTH, BAR_HEIGHT, Vector2(0.0f, 0.5f), MENU_COLOR_BAR_FILL);
        m_barFill[i].SetPosition(Vector3(BAR_LEFT, y, 0.0f));

        InitPlate(m_barKnob[i], KNOB_WIDTH, KNOB_HEIGHT, Vector2(0.5f, 0.5f), MENU_COLOR_KNOB);

        m_valueFont[i].SetScale(ITEM_FONT_SCALE);
        m_valueFont[i].SetPosition(Vector3(VALUE_X, y + FONT_HALF_HEIGHT, 0.0f));
    }

    // 見出し
    const float titleScale = 1.6f;
    m_titleFont.SetText(L"設定");
    m_titleFont.SetScale(titleScale);
    m_titleFont.SetPosition(Vector3(-FULL_WIDTH_CHAR * 2.0f * titleScale * 0.5f, 390.0f, 0.0f));

    // 項目名。ボタン(初期設定に戻す・タイトルへ戻る・閉じる)は真ん中にそろえる
    for (int i = 0; i < enItemNum; i++)
    {
        float y = GetRowY(i) + FONT_HALF_HEIGHT;
        m_itemFont[i].SetText(ITEM_NAMES[i]);
        m_itemFont[i].SetScale(ITEM_FONT_SCALE);
        if (i < SLIDER_NUM)
        {
            m_itemFont[i].SetPosition(Vector3(LABEL_X, y, 0.0f));
        }
        else
        {
            float width = FULL_WIDTH_CHAR * (float)wcslen(ITEM_NAMES[i]) * ITEM_FONT_SCALE;
            m_itemFont[i].SetPosition(Vector3(-width * 0.5f, y, 0.0f));
        }
    }

    // 操作の案内
    const float guideScale = 0.6f;
    // ※矢印(↑↓←→)はフォントに入っていないので使わない(入っていない文字を描くとエラーで止まる)
    const wchar_t* guide = L"上下キー：選ぶ　左右キー：変える　Enter：決定　Esc：閉じる　（マウス・コントローラーも使えます）";
    m_guideFont.SetText(guide);
    m_guideFont.SetScale(guideScale);
    m_guideFont.SetColor(MENU_COLOR_GUIDE);
    // 全角42文字 + 半角10文字くらい
    m_guideFont.SetPosition(Vector3(-(FULL_WIDTH_CHAR * 42.0f + 22.0f * 10.0f) * guideScale * 0.5f, -375.0f, 0.0f));

    Refresh();
    return true;
}

bool SettingsMenu::IsItemEnabled(int item) const
{
    // 「タイトルへ戻る」はゲーム中だけ
    if (item == enItemTitle)
    {
        return m_isInGame;
    }
    return true;
}

float SettingsMenu::GetRowY(int item) const
{
    // 出していない項目の分は、下の項目をつめる
    int slot = item;
    if (m_isInGame == false && item > enItemTitle)
    {
        slot--;
    }
    float y = FIRST_ROW_Y - ROW_SPACE * (float)slot;
    if (item >= SLIDER_NUM)
    {
        y -= BUTTON_GAP;
    }
    return y;
}

void SettingsMenu::Update()
{
    m_frame++;

    // 開いた瞬間のボタン(Escなど)で、すぐ閉じないようにする
    if (m_frame <= 1)
    {
        Vector2 mouse;
        m_hasMousePos = GameInput::GetMouseUIPosition(mouse);
        m_lastMousePos = mouse;
        return;
    }

    // 閉じる
    if (GameInput::IsEscTrigger() || GameInput::IsPadTrigger(enButtonB) || GameInput::IsPadTrigger(enButtonStart))
    {
        Close();
        return;
    }

    UpdateMouse();
    if (IsDead()) { return; }   // マウスで「閉じる」を押した

    UpdateKeyAndPad();
    if (IsDead()) { return; }

    Refresh();
}

bool SettingsMenu::RepeatInput(bool press, float& holdTime)
{
    if (press == false)
    {
        holdTime = 0.0f;
        return false;
    }
    float before = holdTime;
    holdTime += DELTA_TIME;

    if (before == 0.0f)
    {
        return true;   // 押した瞬間
    }
    if (holdTime < REPEAT_DELAY)
    {
        return false;
    }
    // 長押し中は、REPEAT_INTERVAL ごとに1回
    if (before < REPEAT_DELAY)
    {
        return true;
    }
    int beforeCount = (int)((before - REPEAT_DELAY) / REPEAT_INTERVAL);
    int nowCount = (int)((holdTime - REPEAT_DELAY) / REPEAT_INTERVAL);
    return nowCount != beforeCount;
}

void SettingsMenu::UpdateKeyAndPad()
{
    float stickX = g_pad[0]->GetLStickXF();
    float stickY = g_pad[0]->GetLStickYF();

    bool up = GameInput::IsMenuUpPress() || g_pad[0]->IsPress(enButtonUp) || stickY > STICK_THRESHOLD;
    bool down = GameInput::IsMenuDownPress() || g_pad[0]->IsPress(enButtonDown) || stickY < -STICK_THRESHOLD;
    bool left = GameInput::IsMenuLeftPress() || g_pad[0]->IsPress(enButtonLeft) || stickX < -STICK_THRESHOLD;
    bool right = GameInput::IsMenuRightPress() || g_pad[0]->IsPress(enButtonRight) || stickX > STICK_THRESHOLD;

    // 上下で項目を選ぶ(端まで行ったら反対側へ)
    // (出していない項目は飛ばす)
    if (RepeatInput(up, m_holdUp))
    {
        do {
            m_selected = (m_selected + enItemNum - 1) % enItemNum;
        } while (IsItemEnabled(m_selected) == false);
    }
    if (RepeatInput(down, m_holdDown))
    {
        do {
            m_selected = (m_selected + 1) % enItemNum;
        } while (IsItemEnabled(m_selected) == false);
    }

    // 左右で値を変える
    if (RepeatInput(left, m_holdLeft))
    {
        ChangeValue(m_selected, -1);
    }
    if (RepeatInput(right, m_holdRight))
    {
        ChangeValue(m_selected, +1);
    }

    // 決定
    if (GameInput::IsMenuDecideTrigger() || GameInput::IsPadTrigger(enButtonA))
    {
        Decide();
    }
}

void SettingsMenu::UpdateMouse()
{
    Vector2 mouse;
    bool inWindow = GameInput::GetMouseUIPosition(mouse);

    // ドラッグ中は、ボタンを離すまでバーを動かす
    if (m_dragItem >= 0)
    {
        if (GameInput::IsClickPress() == false)
        {
            m_dragItem = -1;
        }
        else if (inWindow)
        {
            SetValueByRate(m_dragItem, (mouse.x - BAR_LEFT) / BAR_WIDTH);
            m_lastMousePos = mouse;
        }
        return;
    }

    if (inWindow == false)
    {
        m_hasMousePos = false;
        return;
    }

    // マウスがのっている行を探す
    int hoverItem = -1;
    for (int i = 0; i < enItemNum; i++)
    {
        if (IsItemEnabled(i) == false) { continue; }
        float y = GetRowY(i);
        if (fabsf(mouse.x) <= ROW_WIDTH * 0.5f && fabsf(mouse.y - y) <= ROW_HEIGHT * 0.5f)
        {
            hoverItem = i;
            break;
        }
    }

    // マウスを動かした時だけ選びなおす(キーで選んだのを、止まっているマウスで上書きしない)
    // (ゲーム中はカーソルが画面の真ん中にあるので、開いただけで項目が選ばれないようにする。
    //  ウィンドウに入ってきた最初のフレームも「動いた」には数えない)
    const float MOVE_THRESHOLD = 3.0f;
    bool moved = m_hasMousePos
        && (fabsf(mouse.x - m_lastMousePos.x) > MOVE_THRESHOLD
            || fabsf(mouse.y - m_lastMousePos.y) > MOVE_THRESHOLD);
    // 基準の位置は、動いた時だけ更新する(ゆっくり動かしても反応するように)
    if (moved || m_hasMousePos == false)
    {
        m_lastMousePos = mouse;
    }
    m_hasMousePos = true;
    if (moved && hoverItem >= 0)
    {
        m_selected = hoverItem;
    }

    if (GameInput::IsClickTrigger() && hoverItem >= 0)
    {
        m_selected = hoverItem;
        if (hoverItem < SLIDER_NUM)
        {
            // バーのあたりをクリックしたら、そこの値にしてドラッグ開始
            if (mouse.x >= BAR_LEFT - KNOB_WIDTH && mouse.x <= BAR_LEFT + BAR_WIDTH + KNOB_WIDTH)
            {
                m_dragItem = hoverItem;
                SetValueByRate(hoverItem, (mouse.x - BAR_LEFT) / BAR_WIDTH);
            }
        }
        else
        {
            Decide();
        }
    }
}

void SettingsMenu::Decide()
{
    switch (m_selected)
    {
    case enItemReset:
        GameSettings::ResetToDefault();
        break;
    case enItemTitle:
        ReturnToTitle();
        break;
    case enItemClose:
        Close();
        break;
    default:
        break;   // バーの項目は左右で変える
    }
}

void SettingsMenu::ChangeValue(int item, int step)
{
    float s = (float)step;
    switch (item)
    {
    case enItemMasterVolume:
        GameSettings::SetMasterVolume(Snap(GameSettings::GetMasterVolume() + VOLUME_STEP * s, VOLUME_STEP));
        break;
    case enItemSeVolume:
        GameSettings::SetSeVolume(Snap(GameSettings::GetSeVolume() + VOLUME_STEP * s, VOLUME_STEP));
        break;
    case enItemMouseSensitivity:
        GameSettings::SetMouseSensitivity(Snap(GameSettings::GetMouseSensitivity() + SENSITIVITY_STEP * s, SENSITIVITY_STEP));
        break;
    case enItemPadSensitivity:
        GameSettings::SetPadSensitivity(Snap(GameSettings::GetPadSensitivity() + SENSITIVITY_STEP * s, SENSITIVITY_STEP));
        break;
    default:
        break;
    }
}

void SettingsMenu::SetValueByRate(int item, float rate)
{
    rate = Clamp01(rate);
    float volume = GameSettings::VOLUME_MIN + (GameSettings::VOLUME_MAX - GameSettings::VOLUME_MIN) * rate;
    float sens = GameSettings::SENSITIVITY_MIN + (GameSettings::SENSITIVITY_MAX - GameSettings::SENSITIVITY_MIN) * rate;

    switch (item)
    {
    case enItemMasterVolume:     GameSettings::SetMasterVolume(Snap(volume, VOLUME_STEP)); break;
    case enItemSeVolume:         GameSettings::SetSeVolume(Snap(volume, VOLUME_STEP)); break;
    case enItemMouseSensitivity: GameSettings::SetMouseSensitivity(Snap(sens, SENSITIVITY_STEP)); break;
    case enItemPadSensitivity:   GameSettings::SetPadSensitivity(Snap(sens, SENSITIVITY_STEP)); break;
    default: break;
    }
}

float SettingsMenu::GetValueRate(int item) const
{
    const float volRange = GameSettings::VOLUME_MAX - GameSettings::VOLUME_MIN;
    const float sensRange = GameSettings::SENSITIVITY_MAX - GameSettings::SENSITIVITY_MIN;
    switch (item)
    {
    case enItemMasterVolume:     return (GameSettings::GetMasterVolume() - GameSettings::VOLUME_MIN) / volRange;
    case enItemSeVolume:         return (GameSettings::GetSeVolume() - GameSettings::VOLUME_MIN) / volRange;
    case enItemMouseSensitivity: return (GameSettings::GetMouseSensitivity() - GameSettings::SENSITIVITY_MIN) / sensRange;
    case enItemPadSensitivity:   return (GameSettings::GetPadSensitivity() - GameSettings::SENSITIVITY_MIN) / sensRange;
    default:                     return 0.0f;
    }
}

void SettingsMenu::Refresh()
{
    // 選んでいる行の帯
    m_cursor.SetPosition(Vector3(0.0f, GetRowY(m_selected), 0.0f));
    m_cursor.Update();

    for (int i = 0; i < enItemNum; i++)
    {
        m_itemFont[i].SetColor(i == m_selected ? MENU_COLOR_TEXT_SELECTED : MENU_COLOR_TEXT);
    }

    for (int i = 0; i < SLIDER_NUM; i++)
    {
        float rate = Clamp01(GetValueRate(i));
        float y = GetRowY(i);

        m_barFill[i].SetScale(Vector3(rate, 1.0f, 1.0f));
        m_barFill[i].Update();

        m_barKnob[i].SetPosition(Vector3(BAR_LEFT + BAR_WIDTH * rate, y, 0.0f));
        m_barKnob[i].Update();

        wchar_t text[32];
        switch (i)
        {
        case enItemMasterVolume:
            // FontRender::SetText は文字列をもう一度 swprintf に通すので、
            // 「%」を表示するには「%%」にしておく(「%」1つだとエラーで止まる)
            swprintf_s(text, L"%d%%%%", (int)roundf(GameSettings::GetMasterVolume() * 100.0f));
            break;
        case enItemSeVolume:
            swprintf_s(text, L"%d%%%%", (int)roundf(GameSettings::GetSeVolume() * 100.0f));
            break;
        case enItemMouseSensitivity:
            swprintf_s(text, L"x%.1f", GameSettings::GetMouseSensitivity());
            break;
        case enItemPadSensitivity:
            swprintf_s(text, L"x%.1f", GameSettings::GetPadSensitivity());
            break;
        default:
            text[0] = L'\0';
            break;
        }
        m_valueFont[i].SetText(text);
        m_valueFont[i].SetColor(i == m_selected ? MENU_COLOR_TEXT_SELECTED : MENU_COLOR_TEXT);
    }
}

void SettingsMenu::Close()
{
    GameSettings::Save();
    GameSettings::SetMenuOpen(false);

    // ゲーム中なら、マウスをまた画面に閉じ込める
    if (FindGO<Game>("game") != nullptr)
    {
        GameInput::SetMouseLock(true);
    }
    DeleteGO(this);
}

void SettingsMenu::ReturnToTitle()
{
    GameSettings::Save();
    GameSettings::SetMenuOpen(false);
    DeleteGO(this);

    // インゲームを片づけて、タイトルを出す
    Game* game = FindGO<Game>("game");
    if (game != nullptr)
    {
        game->ReturnToTitle();
    }
}

void SettingsMenu::Render(RenderContext& rc)
{
    m_background.Draw(rc);
    m_panel.Draw(rc);
    m_cursor.Draw(rc);

    for (int i = 0; i < SLIDER_NUM; i++)
    {
        m_barBack[i].Draw(rc);
        m_barFill[i].Draw(rc);
        m_barKnob[i].Draw(rc);
        m_valueFont[i].Draw(rc);
    }

    m_titleFont.Draw(rc);
    for (int i = 0; i < enItemNum; i++)
    {
        if (IsItemEnabled(i) == false) { continue; }
        m_itemFont[i].Draw(rc);
    }
    m_guideFont.Draw(rc);
}
