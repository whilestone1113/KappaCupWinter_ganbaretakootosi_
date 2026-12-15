#include "stdafx.h"
#include "SettingsMenu.h"
#include "GameSettings.h"
#include "Input.h"
#include "UiSound.h"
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
    const float ROW_SPACE = 58.0f;        // 行の間隔(「操作方法」「神の羽子板」「凧図鑑」をふやしたので、つめた)
    const float BUTTON_GAP = 30.0f;       // バーの行とボタンの行の間の、追加のすき間
    const float ROW_WIDTH = 980.0f;       // 選択中の帯の幅
    const float ROW_HEIGHT = 54.0f;       // 選択中の帯の高さ

    const float LABEL_X = -460.0f;        // 項目名の左端
    const float BAR_LEFT = -60.0f;        // バーの左端
    const float BAR_WIDTH = 400.0f;       // バーの長さ
    const float BAR_HEIGHT = 14.0f;
    const float KNOB_WIDTH = 22.0f;
    const float KNOB_HEIGHT = 40.0f;
    const float VALUE_X = 370.0f;         // 数値の左端
    // 神の羽子板の ON / OFF スイッチ(バーの左端にそろえる)
    const char* SWITCH_ON_TEXTURE = "Assets/sprite/switch_on.DDS";
    const char* SWITCH_OFF_TEXTURE = "Assets/sprite/switch_off.DDS";
    const float SWITCH_WIDTH = 150.0f;
    const float SWITCH_HEIGHT = 50.0f;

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
        L"神の羽子板",
        L"初期設定に戻す",
        L"操作方法",
        L"凧図鑑",
        L"タイトルへ戻る",
        L"閉じる",
    };

    // ---- 操作方法のページ ----
    //  ※ゲームの操作を変えたら、ここも直す(Player.cpp / GameCamera.cpp / Shopkeeper.cpp など)
    //  ※フォント(myfile.spritefont)に無い文字を使うとエラーで止まるので、矢印などは使わない
    const wchar_t* CONTROL_HEADS[] = { L"操作", L"キーボード・マウス", L"コントローラー" };
    const wchar_t* CONTROL_TEXTS[][3] = {
        { L"移動",       L"W A S D",            L"左スティック" },
        { L"視点",       L"マウス",             L"右スティック" },
        { L"射撃",       L"左クリック",         L"A / R2" },
        { L"ねらう",     L"右クリック",         L"L2" },
        { L"ダッシュ",   L"左Shift",            L"B / L1" },
        { L"話しかける", L"左クリック / Enter", L"A" },
        { L"設定画面",   L"Esc",                L"X / START" },
    };
    const float CONTROL_COLUMN_X[] = { -470.0f, -175.0f, 195.0f };   // 列の左はし
    const float CONTROL_HEAD_Y = 285.0f;          // 見出しの中心の高さ
    const float CONTROL_FIRST_ROW_Y = 200.0f;     // 1行目の中心の高さ
    const float CONTROL_ROW_SPACE = 74.0f;        // 行の間隔
    const float CONTROL_FONT_SCALE = 0.8f;
    const float CONTROL_HEAD_SCALE = 0.75f;
    const Vector4 MENU_COLOR_CONTROL_ACTION(1.0f, 0.85f, 0.3f, 1.0f);   // 操作の名前(金色)
    const Vector4 MENU_COLOR_ROW_BACK(1.0f, 1.0f, 1.0f, 0.05f);         // 1行おきの帯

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

    // ---- 下の操作案内の画像(SpriteGen/make_settings_guide.py で作る。大きさは画像と同じにする) ----
    const char* GUIDE_TEXTURE = "Assets/sprite/settings_guide.DDS";
    const char* GUIDE_BACK_TEXTURE = "Assets/sprite/settings_guide_back.DDS";
    const float GUIDE_WIDTH = 1137.0f;
    const float GUIDE_BACK_WIDTH = 418.0f;
    const float GUIDE_HEIGHT = 64.0f;
    const float GUIDE_SCALE = 0.9f;          // 板(はば1100)に入るよう、少し小さく出す
    const float GUIDE_Y = -395.0f;           // 真ん中の高さ

    // ---- 凧図鑑のページの画像(SpriteGen/make_loading.py で作る。大きさは画像と同じにする) ----
    const char* ZUKAN_TEXTURE = "Assets/sprite/kite_zukan.DDS";
    const float ZUKAN_WIDTH = 1800.0f;
    const float ZUKAN_HEIGHT = 720.0f;
    const float ZUKAN_SCALE = 0.86f;         // 見出しと、下の案内の間に入る大きさ
    const float ZUKAN_Y = -10.0f;            // 真ん中の高さ

    void InitGuideImage(SpriteRender& sprite, const char* texture, float width)
    {
        sprite.Init(texture, width * GUIDE_SCALE, GUIDE_HEIGHT * GUIDE_SCALE);
        sprite.SetPivot(Vector2(0.5f, 0.5f));
        sprite.SetPosition(Vector3(0.0f, GUIDE_Y, 0.0f));
        sprite.Update();
    }

    // 作った設定画面(1つだけ。閉じても消さずに使い回す)
    SettingsMenu* s_instance = nullptr;
}

void SettingsMenu::Open()
{
    if (GameSettings::IsMenuOpen())
    {
        return;
    }
    UiSound::Play(UiSound::enDecide);
    // すぐにフラグを立てて、このフレームからゲームを止める
    GameSettings::SetMenuOpen(true);
    GameInput::SetMouseLock(false);
    if (s_instance == nullptr)
    {
        // 最初の1回だけ作る(Start で画像などを作って、そのまま開く)
        s_instance = NewGO<SettingsMenu>(MENU_PRIORITY, "settingsMenu");
    }
    else
    {
        s_instance->Show();
    }
}

void SettingsMenu::Prepare()
{
    if (s_instance == nullptr)
    {
        s_instance = NewGO<SettingsMenu>(MENU_PRIORITY, "settingsMenu");
    }
}

SettingsMenu::~SettingsMenu()
{
    if (s_instance == this)
    {
        s_instance = nullptr;
    }
}

void SettingsMenu::Show()
{
    // まだ画像などを作っていない(Start 前)なら、Start の最後で開くのでここでは何もしない
    if (m_isBuilt == false)
    {
        return;
    }
    m_isOpen = true;
    // ゲーム中に開いたか(「タイトルへ戻る」はゲーム中だけ出す)
    m_isInGame = (FindGO<Game>("game") != nullptr);
    // 前に開いた時の状態を残さない(毎回、一番上の項目から)
    m_selected = 0;
    m_frame = 0;
    m_dragItem = -1;
    m_hasMousePos = false;
    SetControlsPage(false);   // ←押しっぱなしの入力などもここで消す
    Layout();
    Refresh();
}

void SettingsMenu::Layout()
{
    for (int i = 0; i < SLIDER_NUM; i++)
    {
        float y = GetRowY(i);
        m_barBack[i].SetPosition(Vector3(BAR_LEFT, y, 0.0f));
        m_barBack[i].Update();
        m_barFill[i].SetPosition(Vector3(BAR_LEFT, y, 0.0f));
        m_valueFont[i].SetPosition(Vector3(VALUE_X, y + FONT_HALF_HEIGHT, 0.0f));
    }
    m_oneShotSwitchOn.SetPosition(Vector3(BAR_LEFT, GetRowY(enItemOneShot), 0.0f));
    m_oneShotSwitchOn.Update();
    m_oneShotSwitchOff.SetPosition(Vector3(BAR_LEFT, GetRowY(enItemOneShot), 0.0f));
    m_oneShotSwitchOff.Update();
    // 項目名。ボタン(初期設定に戻す・タイトルへ戻る・閉じる)は真ん中にそろえる
    for (int i = 0; i < enItemNum; i++)
    {
        float y = GetRowY(i) + FONT_HALF_HEIGHT;
        if (i < SLIDER_NUM || i == enItemOneShot)
        {
            m_itemFont[i].SetPosition(Vector3(LABEL_X, y, 0.0f));
        }
        else
        {
            float width = FULL_WIDTH_CHAR * (float)wcslen(ITEM_NAMES[i]) * ITEM_FONT_SCALE;
            m_itemFont[i].SetPosition(Vector3(-width * 0.5f, y, 0.0f));
        }
    }
}

bool SettingsMenu::Start()
{
    InitPlate(m_background, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT, Vector2(0.5f, 0.5f), MENU_COLOR_BACKGROUND);
    m_background.SetPosition(Vector3::Zero);
    m_background.Update();

    InitPlate(m_panel, PANEL_WIDTH, PANEL_HEIGHT, Vector2(0.5f, 0.5f), MENU_COLOR_PANEL);
    m_panel.SetPosition(Vector3::Zero);
    m_panel.Update();

    InitPlate(m_cursor, ROW_WIDTH, ROW_HEIGHT, Vector2(0.5f, 0.5f), MENU_COLOR_CURSOR);

    // (位置は Layout() で合わせる)
    for (int i = 0; i < SLIDER_NUM; i++)
    {
        InitPlate(m_barBack[i], BAR_WIDTH, BAR_HEIGHT, Vector2(0.0f, 0.5f), MENU_COLOR_BAR_BACK);
        InitPlate(m_barFill[i], BAR_WIDTH, BAR_HEIGHT, Vector2(0.0f, 0.5f), MENU_COLOR_BAR_FILL);
        InitPlate(m_barKnob[i], KNOB_WIDTH, KNOB_HEIGHT, Vector2(0.5f, 0.5f), MENU_COLOR_KNOB);
        m_valueFont[i].SetScale(ITEM_FONT_SCALE);
    }
    m_oneShotSwitchOn.Init(SWITCH_ON_TEXTURE, SWITCH_WIDTH, SWITCH_HEIGHT);
    m_oneShotSwitchOn.SetPivot(Vector2(0.0f, 0.5f));
    m_oneShotSwitchOff.Init(SWITCH_OFF_TEXTURE, SWITCH_WIDTH, SWITCH_HEIGHT);
    m_oneShotSwitchOff.SetPivot(Vector2(0.0f, 0.5f));

    // 見出し
    const float titleScale = 1.6f;
    m_titleFont.SetText(L"設定");
    m_titleFont.SetScale(titleScale);
    m_titleFont.SetPosition(Vector3(-FULL_WIDTH_CHAR * 2.0f * titleScale * 0.5f, 390.0f, 0.0f));

    // 項目名(位置は Layout() で合わせる)
    for (int i = 0; i < enItemNum; i++)
    {
        m_itemFont[i].SetText(ITEM_NAMES[i]);
        m_itemFont[i].SetScale(ITEM_FONT_SCALE);
    }

    // 操作の案内(キーの絵 + 説明の画像。板の下のほうの真ん中)
    InitGuideImage(m_guideImage, GUIDE_TEXTURE, GUIDE_WIDTH);

    // 操作方法のページ
    InitControlsPage();

    // 開くために作ったのなら、そのまま開く(Prepare() で先に作っただけなら、かくしておく)
    m_isBuilt = true;
    if (GameSettings::IsMenuOpen())
    {
        Show();
    }
    return true;
}

void SettingsMenu::InitControlsPage()
{
    // 見出し(操作 / キーボード・マウス / コントローラー)
    for (int c = 0; c < CONTROL_COLUMN_NUM; c++)
    {
        m_controlHeadFont[c].SetText(CONTROL_HEADS[c]);
        m_controlHeadFont[c].SetScale(CONTROL_HEAD_SCALE);
        m_controlHeadFont[c].SetColor(MENU_COLOR_GUIDE);
        m_controlHeadFont[c].SetPosition(Vector3(CONTROL_COLUMN_X[c], CONTROL_HEAD_Y + FONT_HALF_HEIGHT * CONTROL_HEAD_SCALE, 0.0f));
    }
    // 見出しの下の線
    InitPlate(m_controlHeadLine, ROW_WIDTH, 3.0f, Vector2(0.5f, 0.5f), MENU_COLOR_BAR_FILL);
    m_controlHeadLine.SetPosition(Vector3(0.0f, (CONTROL_HEAD_Y + CONTROL_FIRST_ROW_Y) * 0.5f, 0.0f));
    m_controlHeadLine.Update();

    // 操作の行
    for (int r = 0; r < CONTROL_ROW_NUM; r++)
    {
        float y = CONTROL_FIRST_ROW_Y - CONTROL_ROW_SPACE * (float)r;
        for (int c = 0; c < CONTROL_COLUMN_NUM; c++)
        {
            FontRender& font = m_controlFont[r][c];
            font.SetText(CONTROL_TEXTS[r][c]);
            font.SetScale(CONTROL_FONT_SCALE);
            font.SetColor(c == 0 ? MENU_COLOR_CONTROL_ACTION : MENU_COLOR_TEXT);
            font.SetPosition(Vector3(CONTROL_COLUMN_X[c], y + FONT_HALF_HEIGHT * CONTROL_FONT_SCALE, 0.0f));
        }
        // 1行おきに、うすい帯を敷く
        InitPlate(m_controlRowBack[r], ROW_WIDTH, CONTROL_ROW_SPACE - 6.0f, Vector2(0.5f, 0.5f),
            (r % 2 == 0) ? MENU_COLOR_ROW_BACK : Vector4(0.0f, 0.0f, 0.0f, 0.0f));
        m_controlRowBack[r].SetPosition(Vector3(0.0f, y, 0.0f));
        m_controlRowBack[r].Update();
    }

    // 「設定にもどる」の案内(画像)
    InitGuideImage(m_controlGuideImage, GUIDE_BACK_TEXTURE, GUIDE_BACK_WIDTH);

    // 凧図鑑のページの絵
    m_zukanImage.Init(ZUKAN_TEXTURE, ZUKAN_WIDTH * ZUKAN_SCALE, ZUKAN_HEIGHT * ZUKAN_SCALE);
    m_zukanImage.SetPivot(Vector2(0.5f, 0.5f));
    m_zukanImage.SetPosition(Vector3(0.0f, ZUKAN_Y, 0.0f));
    m_zukanImage.Update();
}

void SettingsMenu::SetZukanPage(bool isOpen)
{
    SetControlsPage(false);   // 見出しを「設定」にもどして、押しっぱなしの入力なども消す
    m_isZukanPage = isOpen;
    if (isOpen)
    {
        const float titleScale = 1.6f;
        const wchar_t* title = L"凧図鑑";
        m_titleFont.SetText(title);
        m_titleFont.SetPosition(Vector3(-FULL_WIDTH_CHAR * (float)wcslen(title) * titleScale * 0.5f, 390.0f, 0.0f));
    }
}

void SettingsMenu::SetControlsPage(bool isOpen)
{
    m_isControlsPage = isOpen;
    m_isZukanPage = false;
    // 見出しを「操作方法」/「設定」に切りかえる(真ん中にそろえる)
    const float titleScale = 1.6f;
    const wchar_t* title = isOpen ? L"操作方法" : L"設定";
    m_titleFont.SetText(title);
    m_titleFont.SetPosition(Vector3(-FULL_WIDTH_CHAR * (float)wcslen(title) * titleScale * 0.5f, 390.0f, 0.0f));
    // ページを切りかえた時に、ドラッグ中のバーや押しっぱなしの入力が残らないようにする
    m_dragItem = -1;
    m_holdUp = m_holdDown = m_holdLeft = m_holdRight = 0.0f;
}

void SettingsMenu::UpdateControlsPage()
{
    // Esc・B・START・クリック・Enter・A のどれでも、設定のページにもどる
    if (GameInput::IsEscTrigger() || GameInput::IsPadTrigger(enButtonB) || GameInput::IsPadTrigger(enButtonStart)
        || GameInput::IsClickTrigger() || GameInput::IsMenuDecideTrigger() || GameInput::IsPadTrigger(enButtonA))
    {
        UiSound::Play(UiSound::enCancel);
        SetControlsPage(false);
    }
}

bool SettingsMenu::IsItemEnabled(int item) const
{
    // 「タイトルへ戻る」はゲーム中だけ
    if (item == enItemTitle)
    {
        return m_isInGame;
    }
    // 「神の羽子板」は、解放した後だけ
    if (item == enItemOneShot)
    {
        return GameSettings::IsOneShotUnlocked();
    }
    return true;
}

float SettingsMenu::GetRowY(int item) const
{
    // 出していない項目の分は、下の項目をつめる
    int slot = item;
    if (IsItemEnabled(enItemOneShot) == false && item > enItemOneShot)
    {
        slot--;
    }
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
    // 閉じている(かくしている)間は何もしない
    if (m_isOpen == false)
    {
        return;
    }
    m_frame++;

    // 開いた瞬間のボタン(Escなど)で、すぐ閉じないようにする
    if (m_frame <= 1)
    {
        Vector2 mouse;
        m_hasMousePos = GameInput::GetMouseUIPosition(mouse);
        m_lastMousePos = mouse;
        return;
    }

    // 操作方法・凧図鑑のページを出している間は、もどる入力だけ見る
    if (m_isControlsPage || m_isZukanPage)
    {
        UpdateControlsPage();
        return;
    }

    // 閉じる
    if (GameInput::IsEscTrigger() || GameInput::IsPadTrigger(enButtonB) || GameInput::IsPadTrigger(enButtonStart))
    {
        Close();
        return;
    }

    const int prevSelected = m_selected;
    UpdateMouse();
    if (m_isOpen == false) { return; }   // マウスで「閉じる」を押した

    UpdateKeyAndPad();
    if (m_isOpen == false) { return; }

    // マウス・キー・コントローラーのどれかで、えらんでいる項目が変わった
    if (m_selected != prevSelected)
    {
        UiSound::Play(UiSound::enMove);
    }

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
    // バーの項目は決定しても何も起きない。「閉じる」は Close で、もどる音を鳴らす
    if (m_selected >= SLIDER_NUM && m_selected != enItemClose)
    {
        UiSound::Play(UiSound::enDecide);
    }

    switch (m_selected)
    {
    case enItemOneShot:
        GameSettings::SetOneShotOn(GameSettings::IsOneShotOn() == false);
        break;
    case enItemReset:
        GameSettings::ResetToDefault();
        break;
    case enItemControls:
        SetControlsPage(true);
        break;
    case enItemZukan:
        SetZukanPage(true);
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
    const float prevRate = GetValueRate(item);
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
    case enItemOneShot:
        // 左右のどちらでも、使う / 使わない を切りかえる
        GameSettings::SetOneShotOn(GameSettings::IsOneShotOn() == false);
        UiSound::Play(UiSound::enDecide);
        break;
    default:
        break;
    }

    // バーの値が変わった時だけ鳴らす(端まで行っている時は鳴らさない)
    if (GetValueRate(item) != prevRate)
    {
        UiSound::Play(UiSound::enMove);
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

    // 神の羽子板は ON / OFF スイッチの画像(Render で、今の状態のほうを出す)
}

void SettingsMenu::Close()
{
    UiSound::Play(UiSound::enCancel);
    GameSettings::Save();
    GameSettings::SetMenuOpen(false);

    // ゲーム中なら、マウスをまた画面に閉じ込める
    if (FindGO<Game>("game") != nullptr)
    {
        GameInput::SetMouseLock(true);
    }
    // 消さずにかくすだけ(次に開く時に作り直さなくてすむ)
    m_isOpen = false;
}

void SettingsMenu::ReturnToTitle()
{
    GameSettings::Save();
    GameSettings::SetMenuOpen(false);
    m_isOpen = false;

    // インゲームを片づけて、タイトルを出す
    Game* game = FindGO<Game>("game");
    if (game != nullptr)
    {
        game->ReturnToTitle();
    }
}

void SettingsMenu::Render(RenderContext& rc)
{
    if (m_isOpen == false)
    {
        return;
    }
    m_background.Draw(rc);

    // 凧図鑑のページ(カードの絵が大きいので、真ん中の板は出さない)
    if (m_isZukanPage)
    {
        m_zukanImage.Draw(rc);
        m_titleFont.Draw(rc);
        m_controlGuideImage.Draw(rc);
        return;
    }

    m_panel.Draw(rc);

    // 操作方法のページ
    if (m_isControlsPage)
    {
        m_titleFont.Draw(rc);
        for (auto& back : m_controlRowBack) { back.Draw(rc); }
        m_controlHeadLine.Draw(rc);
        for (auto& font : m_controlHeadFont) { font.Draw(rc); }
        for (int r = 0; r < CONTROL_ROW_NUM; r++)
        {
            for (int c = 0; c < CONTROL_COLUMN_NUM; c++)
            {
                m_controlFont[r][c].Draw(rc);
            }
        }
        m_controlGuideImage.Draw(rc);
        return;
    }

    m_cursor.Draw(rc);

    for (int i = 0; i < SLIDER_NUM; i++)
    {
        m_barBack[i].Draw(rc);
        m_barFill[i].Draw(rc);
        m_barKnob[i].Draw(rc);
        m_valueFont[i].Draw(rc);
    }

    if (IsItemEnabled(enItemOneShot))
    {
        if (GameSettings::IsOneShotOn())
        {
            m_oneShotSwitchOn.Draw(rc);
        }
        else
        {
            m_oneShotSwitchOff.Draw(rc);
        }
    }

    m_titleFont.Draw(rc);
    for (int i = 0; i < enItemNum; i++)
    {
        if (IsItemEnabled(i) == false) { continue; }
        m_itemFont[i].Draw(rc);
    }
    m_guideImage.Draw(rc);
}
