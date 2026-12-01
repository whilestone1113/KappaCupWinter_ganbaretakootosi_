#pragma once

// ロード画面
//  ・タイトルからインゲームに進む時に出す
//  ・先にロード画面を1回表示してから Game を作る(読み込み中は画面が止まるため)
//  ・読み込みが全部終わったら「READY!」を出して、スタートの入力を待つ
//    (待っている間はゲームを止める。GameSettings::IsWaitingStart() が true)
//  ・スタートが押されたら、フェードアウトして「3・2・1・スタート！」(筆文字)
//  ・「スタート！」が出た時に、ゲームが動き出す
class Loading : public IGameObject
{
public:
    ~Loading();
    bool Start();
    void Update();
    void Render(RenderContext& rc);

private:
    void ApplyAlpha(float alpha);   // 全体の透明度を変える
    void UpdateCountdown();         // 3・2・1・スタート！
    void SetCountText(int index);   // カウントダウンの文字を変える(0=3, 1=2, 2=1, 3=スタート！)

private:
    SpriteRender m_background;      // 背景(画面全体)
    FontRender   m_titleFont;       // NOW LOADING...
    FontRender   m_messageFont;     // ひとこと
    FontRender   m_guideHeadFont;   // 操作方法の見出し
    FontRender   m_guideFont1;      // 操作方法1行目
    FontRender   m_guideFont2;      // 操作方法2行目
    FontRender   m_startFont;       // スタートの案内(読み込みが終わったら出す)
    FontRender   m_countFont;       // カウントダウン(筆文字)

    int   m_frame = 0;              // ロード画面が出てからのフレーム数
    bool  m_isGameCreated = false;  // Gameを作ったか
    int   m_framesAfterCreate = 0;  // Gameを作ってからのフレーム数
    bool  m_isReady = false;        // 読み込みが終わって、スタート待ちか
    bool  m_isStarted = false;      // スタートが押されたか(フェードアウト中)
    float m_blinkTimer = 0.0f;      // スタート案内の点滅用
    bool  m_isCountdown = false;    // カウントダウン中か
    int   m_countIndex = -1;        // 今出している文字(0=3, 1=2, 2=1, 3=スタート！)
    float m_countTimer = 0.0f;      // 今の文字を出してからの時間(秒)
    float m_countHalfWidth = 0.0f;  // 今の文字の幅の半分(大きさ1の時)
    float m_alpha = 1.0f;           // 透明度(1.0 = 見える、0.0 = 消える)
};
