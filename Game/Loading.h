#pragma once

#include "ControlHint.h"

class Game;
class Title;

// ロード画面
//  ・タイトルからインゲームに進む時に出す
//  ・先にロード画面を1回表示してから Game を作る(読み込み中は画面が止まるため)
//  ・右下にローディングのゲージ、左下に操作説明のヒントを出す
//  ・読み込みが全部終わったら「READY!」を出して、ロード画面をフェードアウトする
//  ・ゲーム画面で、プレイヤーが店の外から店主(Shopkeeper)に話しかけるのを待つ
//    (待っている間はゲームを止める。GameSettings::IsWaitingStart() が true)
//    会話が終わって、崖の前へ移動したらカウントダウン
//    (店主がいない時は、前と同じく「クリックでスタート」を出して入力を待つ)
//  ・スタートが押されたら「3・2・1・スタート！」(筆文字)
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
    void UpdateGauge();             // ゲージの長さを m_gaugeRate に合わせる
    void UpdateCountdown();         // 3・2・1・スタート！
    void SetCountText(int index);   // カウントダウンの文字を変える(0=3, 1=2, 2=1, 3=スタート！)

private:
    SpriteRender m_background;      // 背景の画像(画面全体)
    FontRender   m_titleFont;       // NOW LOADING...
    SpriteRender m_gaugeFrame;      // ゲージのふち(右下)
    SpriteRender m_gaugeBack;       // ゲージの後ろ
    SpriteRender m_gaugeFill;       // ゲージの中身
    ControlHint  m_hint;            // 操作説明のヒント(左下)
    FontRender   m_startFont;       // スタートの案内(ロード画面が消えた後、ゲーム画面の上に出す)
    FontRender   m_countFont;       // カウントダウン(筆文字)

    int   m_frame = 0;              // ロード画面が出てからのフレーム数
    bool  m_isGameCreated = false;  // Gameを作ったか
    Game* m_game = nullptr;         // 作った Game(読み込みの進み具合を見る)
    int   m_framesAfterCreate = 0;  // Gameの読み込みが終わってからのフレーム数
    bool  m_isReady = false;        // 読み込みが終わったか(ロード画面のフェードアウト中)
    bool  m_isFadedOut = false;     // ロード画面が消えたか(ゲーム画面でスタート待ち)
    bool  m_isIntro = false;        // 店主に話しかけるのを待っているか
    float m_blinkTimer = 0.0f;      // スタート案内の点滅用
    bool  m_isCountdown = false;    // カウントダウン中か
    int   m_countIndex = -1;        // 今出している文字(0=3, 1=2, 2=1, 3=スタート！)
    float m_countTimer = 0.0f;      // 今の文字を出してからの時間(秒)
    float m_countHalfWidth = 0.0f;  // 今の文字の幅の半分(大きさ1の時)
    float m_gaugeRate = 0.0f;       // ゲージの長さ(0.0〜1.0)
    float m_alpha = 1.0f;           // 透明度(1.0 = 見える、0.0 = 消える)
};


// タイトルへ戻る時(リザルト・設定画面の「タイトルへ戻る」・起動した時)のロード画面
//  ・先にロード画面を1回表示してから Title を作る(タイトルの背景のマップの読み込みで画面が止まるため)
//  ・タイトルの読み込みが終わったら、ロード画面をフェードアウトして消える
//  ・ロード画面が出ている間は、タイトルの操作は受け付けない(Title::Update が見る)
//  ・NewGO<TitleLoading>(10, TitleLoading::NAME) で作る(優先度を高くして、タイトルの文字より上に描く)
class TitleLoading : public IGameObject
{
public:
    static constexpr const char* NAME = "titleLoading";
    ~TitleLoading();
    // ゲームを起動した時のロード画面にする(白い画面 + 端に赤い紐 + 真ん中に文字とゲージだけ)
    //  NewGO のすぐ後(Start の前)に呼ぶ
    void SetBootStyle() { m_isBootStyle = true; }
    bool Start();
    void Update();
    void Render(RenderContext& rc);

private:
    void ApplyAlpha(float alpha);

    SpriteRender m_background;
    FontRender   m_titleFont;       // NOW LOADING...
    SpriteRender m_gaugeFrame;
    SpriteRender m_gaugeBack;
    SpriteRender m_gaugeFill;
    ControlHint  m_hint;

    bool  m_isBootStyle = false;    // 起動した時の、シンプルなロード画面か
    Vector3 m_frameColor;           // ゲージのふちの色
    Vector3 m_backColor;            // ゲージの後ろの色
    Vector4 m_textColor;            // 文字の色

    Title* m_title = nullptr;       // 作ったタイトル
    int   m_frame = 0;
    int   m_framesAfterLoaded = 0;
    bool  m_isReady = false;
    float m_gaugeRate = 0.0f;
    float m_alpha = 1.0f;
};
