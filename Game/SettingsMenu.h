#pragma once

// 設定画面
//  ・タイトル画面とゲーム中に Esc で開く(コントローラーは、タイトル画面は Aボタン、ゲーム中は START)
//  ・開いている間はゲームが止まる(GameSettings::IsMenuOpen() が true)
//  ・音量と視点感度を変えられる。閉じた時に settings.ini に保存する
//  ・ゲーム中に開いた時は「タイトルへ戻る」も選べる
//  ・「神の羽子板」を解放したら、使う / 使わない も切りかえられる(すぐに反映)
//  ・「操作方法」「凧図鑑」は別のページで見せる
//
//  操作
//   キーボード     : ↑↓(W S)で選ぶ、←→(A D)で値を変える、Enter/Spaceで決定、Escで閉じる
//   マウス         : 項目にのせて選ぶ、バーをクリック・ドラッグで値を変える、ボタンをクリック
//   コントローラー : 十字キー/左スティックで選ぶ・変える、Aで決定、B/STARTで閉じる
class SettingsMenu : public IGameObject
{
public:
    // 設定画面を開く(もう開いていたら何もしない)
    //  ※画像などを作るのは最初の1回だけ。閉じても消さずにかくしておき、次はそれをまた出す
    //   (開くたびに作り直すと、開く・閉じる時に処理落ちするため)
    static void Open();
    // 開かずに、先に作っておくだけ(タイトル画面で呼ぶ。最初に開く時も処理落ちしないように)
    static void Prepare();

    ~SettingsMenu();
    bool Start();
    void Update();
    void Render(RenderContext& rc);

private:
    enum EnItem
    {
        enItemMasterVolume,     // 全体音量
        enItemSeVolume,         // 効果音量
        enItemMouseSensitivity, // マウス感度
        enItemPadSensitivity,   // パッド感度
        enItemOneShot,          // 神の羽子板 使う / 使わない(「神業」をクリアして解放した時だけ)
        enItemReset,            // 初期設定に戻す
        enItemControls,         // 操作方法(別のページで、キーボードとコントローラーの操作を見せる)
        enItemZukan,            // 凧図鑑(別のページで、凧の種類と点数を見せる。ロード画面と同じカード)
        enItemTitle,            // タイトルへ戻る(ゲーム中だけ)
        enItemClose,            // 閉じる
        enItemNum
    };
    static constexpr int SLIDER_NUM = enItemOneShot; // バーで値を変える項目の数

    void Show();                            // 開いた時の状態にもどして出す
    void Layout();                          // 項目の位置を合わせる(ゲーム中かどうかで行がかわる)
    void Close();
    void ReturnToTitle();                   // ゲームをやめてタイトルへ
    bool IsItemEnabled(int item) const;     // その項目を出しているか
    void UpdateKeyAndPad();
    void UpdateMouse();
    void Decide();                          // 選んでいる項目で決定
    void ChangeValue(int item, int step);   // step = -1 か +1
    void SetValueByRate(int item, float rate);
    float GetValueRate(int item) const;     // 今の値を 0.0〜1.0 にしたもの
    void Refresh();                         // 表示を今の値に合わせる

    // 押しっぱなしで繰り返す入力。押した瞬間と、長押し中に一定間隔で true
    bool RepeatInput(bool press, float& holdTime);

    float GetRowY(int item) const;

    // ---- 操作方法のページ ----
    void InitControlsPage();
    void SetControlsPage(bool isOpen);      // 操作方法のページを開く / 設定にもどる
    void UpdateControlsPage();

    static constexpr int CONTROL_ROW_NUM = 7;      // 操作の行の数
    static constexpr int CONTROL_COLUMN_NUM = 3;   // 操作 / キーボード・マウス / コントローラー
    bool m_isControlsPage = false;                 // 操作方法のページを出しているか
    FontRender m_controlHeadFont[CONTROL_COLUMN_NUM];
    FontRender m_controlFont[CONTROL_ROW_NUM][CONTROL_COLUMN_NUM];
    SpriteRender m_controlHeadLine;                // 見出しの下の線
    SpriteRender m_controlRowBack[CONTROL_ROW_NUM];// 1行おきのうすい帯(読みやすくする)
    SpriteRender m_controlGuideImage;   // 「設定にもどる」の案内(画像)

    // ---- 凧図鑑のページ ----
    //  画像は SpriteGen/make_loading.py で、ロード画面といっしょに作る(kite_zukan.DDS)
    void SetZukanPage(bool isOpen);         // 凧図鑑のページを開く / 設定にもどる
    bool m_isZukanPage = false;             // 凧図鑑のページを出しているか
    SpriteRender m_zukanImage;

private:
    SpriteRender m_background;                   // 画面全体を暗くする
    SpriteRender m_panel;                        // 真ん中の板
    SpriteRender m_cursor;                       // 選んでいる行の帯
    SpriteRender m_barBack[SLIDER_NUM];          // バーの下地
    SpriteRender m_barFill[SLIDER_NUM];          // バーの中身
    SpriteRender m_barKnob[SLIDER_NUM];          // バーのつまみ

    FontRender m_titleFont;
    FontRender m_itemFont[enItemNum];
    FontRender m_valueFont[SLIDER_NUM];
    SpriteRender m_oneShotSwitchOn;              // 神の羽子板の ON / OFF スイッチ(画像は SpriteGen/make_switch.py)
    SpriteRender m_oneShotSwitchOff;
    SpriteRender m_guideImage;   // 操作の案内(キーの絵 + 説明。SpriteGen/make_settings_guide.py)

    bool  m_isBuilt = false;    // Start で画像などを作り終わったか
    bool  m_isOpen = false;     // 出しているか(閉じている間は何もしない)
    bool  m_isInGame = false;   // ゲーム中に開いたか
    int   m_selected = 0;       // 選んでいる項目
    int   m_frame = 0;          // 開いてからのフレーム数
    int   m_dragItem = -1;      // マウスでドラッグ中のバー(-1 = なし)
    bool  m_hasMousePos = false;
    Vector2 m_lastMousePos = Vector2::Zero;

    float m_holdUp = 0.0f;
    float m_holdDown = 0.0f;
    float m_holdLeft = 0.0f;
    float m_holdRight = 0.0f;
};
