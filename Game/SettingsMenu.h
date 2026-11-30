#pragma once

// 設定画面
//  ・タイトル画面とゲーム中に Esc(コントローラーは START)で開く
//  ・開いている間はゲームが止まる(GameSettings::IsMenuOpen() が true)
//  ・音量と視点感度を変えられる。閉じた時に settings.ini に保存する
//  ・ゲーム中に開いた時は「タイトルへ戻る」も選べる
//
//  操作
//   キーボード     : ↑↓(W S)で選ぶ、←→(A D)で値を変える、Enter/Spaceで決定、Escで閉じる
//   マウス         : 項目にのせて選ぶ、バーをクリック・ドラッグで値を変える、ボタンをクリック
//   コントローラー : 十字キー/左スティックで選ぶ・変える、Aで決定、B/STARTで閉じる
class SettingsMenu : public IGameObject
{
public:
    // 設定画面を開く(もう開いていたら何もしない)
    static void Open();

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
        enItemReset,            // 初期設定に戻す
        enItemTitle,            // タイトルへ戻る(ゲーム中だけ)
        enItemClose,            // 閉じる
        enItemNum
    };
    static constexpr int SLIDER_NUM = enItemReset;   // バーで値を変える項目の数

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
    FontRender m_guideFont;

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
