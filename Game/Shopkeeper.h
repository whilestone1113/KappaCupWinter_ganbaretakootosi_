#pragma once

class Player;
class GameCamera;

// 屋台(凧落とし屋)の店主
//  ・ゲームが始まる前に、プレイヤーは店の外にいる
//  ・歩いて店主に近づき、クリックで話しかける(会話はクリックで進む)
//  ・会話が終わったら、画面を暗くして崖の前(ゲームをする所)へ移動する
//  ・そのあと Loading が「3・2・1・スタート！」を始める
//  ・店主はゲーム中も、屋台の中に立っている
class Shopkeeper : public IGameObject
{
public:
    ~Shopkeeper();
    bool Start();
    void Update();
    void Render(RenderContext& rc);

    // 話しかける所から始める(Loading が、ロード画面が消えた時に呼ぶ)
    void BeginIntro();
    // 崖の前へ移動し終わったか(true になったら Loading がカウントダウンを始める)
    bool IsIntroFinished() const { return m_state == enState_Finished; }

private:
    enum EnState
    {
        enState_Wait,      // ロード中(まだ何もしない)
        enState_Walk,      // 店の外を歩ける。近づくと「クリックで話しかける」
        enState_Talk,      // 会話中(クリックで次の文へ)
        enState_FadeOut,   // 画面を暗くする
        enState_FadeIn,    // 崖の前へ移動して、画面を明るくする
        enState_Finished,  // おしまい(ゲーム中は立っているだけ)
    };

    void UpdateWalk();
    void UpdateTalk();
    void UpdateFade();
    void UpdateHeadMark();               // 頭の上の「▼」
    void UpdateModelMotion();            // 息をしているような動き、しゃべる時のはね
    void SetLine(int index);             // 会話の index 番目の文を出し始める
    void TurnCameraToShopkeeper();       // カメラを少しずつ店主のほうへ向ける
    bool IsNear() const;                 // 話しかけられるくらい近いか
    void SetFade(float alpha);           // 黒い幕の濃さ(0.0〜1.0)

private:
    EnState m_state = enState_Wait;

    // 店主のモデル(灰色の人形)
    ModelRender   m_model;

    // 「店主に話しかけよう」(画面の上)と、「クリックで話しかける」(真ん中の下)
    FontRender m_goalFont;
    FontRender m_talkPromptFont;
    bool       m_isNear = false;

    // 頭の上の「▼」
    FontRender m_headMarkFont;
    bool       m_isHeadMarkVisible = false;

    // 会話の箱
    SpriteRender m_boxFrame;            // ふち(金色)
    SpriteRender m_boxBack;             // 中(こん色)
    SpriteRender m_namePlate;           // 名前の札(朱色)
    FontRender   m_nameFont;            // 「店主」
    FontRender   m_textFont;            // 会話の文
    FontRender   m_nextFont;            // 「▼」(クリックで次へ)
    int   m_lineIndex = 0;              // 今の文の番号
    float m_shownChars = 0.0f;          // 今、何文字目まで出ているか(1文字ずつ出す)
    wchar_t m_textBuffer[128] = {};

    // 画面を暗くする黒い幕
    SpriteRender m_fade;
    float m_fadeAlpha = 0.0f;

    float m_blinkTimer = 0.0f;          // 点滅用

    Player*     m_player = nullptr;
    GameCamera* m_camera = nullptr;
};
