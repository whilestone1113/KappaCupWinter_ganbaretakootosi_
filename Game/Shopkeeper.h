#pragma once

#include <vector>

class Player;
class GameCamera;

// 屋台(凧落とし屋)の店主
//  ・ゲームが始まる前に、プレイヤーは店の外にいる
//  ・歩いて店主に近づき、クリックで話しかける(会話はクリックで進む)
//  ・会話の最後に「試し打ちしていくかい？」と聞く(する / すぐ本番へ)
//    (「難しい」「神業」の時は聞かずに、すぐ本番へ)
//  ・会話が終わったら、画面を暗くして崖の前(ゲームをする所)へ移動する
//  ・試し打ちをえらんだ時は、崖の前で凧を5つ落とすまで練習する(Enter / Y で、とちゅうでも終われる)
//    → 「チュートリアルを終えますか？」と聞く。「はい」なら本番へ
//    → 「いいえ」なら、そのまま自由に練習。店主に話しかけたら本番へ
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
    // まだ店主に話しかけていないか(ロード中〜店の外を歩いている間)
    bool IsBeforeTalk() const { return m_state == enState_Wait || m_state == enState_Walk; }
    // 店主がいて、まだ話しかけていないか(この間は、残り時間と得点を出さない。Game / Player が見る)
    static bool IsWaitingFirstTalk();
    // 店主がいて、設定画面を開いてよい場面か(歩いている間・会話中・試し打ち中)
    //  ロード中、画面を暗くしている間、カウントダウンからあとは false
    static bool CanOpenSettings();

private:
    enum EnState
    {
        enState_Wait,      // ロード中(まだ何もしない)
        enState_Walk,      // 店の外を歩ける。近づくと「クリックで話しかける」
        enState_Talk,      // 会話中(クリックで次の文へ)
        enState_Choice,    // 「試し打ちしていくかい？」(する / しない をえらぶ)
        enState_FadeOut,   // 画面を暗くする
        enState_FadeIn,    // 崖の前へ移動して、画面を明るくする
        enState_Practice,  // 試し打ち中(凧を何個か落とすか、スキップで終わる)
        enState_PracticeConfirm, // 「チュートリアルを終えますか？」(はい / いいえ。聞いている間はゲームを止める)
        enState_PracticeFree,    // 「いいえ」のあと、自由に試し打ち。店主に話しかけたら本番へ
        enState_PracticeEnd, // 試し打ちおしまい(店主のひとこと → 本番へ)
        enState_PracticeFadeOut, // 試し打ちのあと、画面を暗くする(真っ暗な間に凧・得点・立ち位置を最初に戻す)
        enState_PracticeFadeIn,  // 画面を明るくして、本番へ
        enState_Finished,  // おしまい(ゲーム中は立っているだけ)
    };

    void UpdateWalk();
    void UpdateTalk();
    void UpdateChoice();
    void UpdateFade();
    void UpdatePractice();
    void OpenPracticeConfirm(bool isGoal); // 「チュートリアルを終えますか？」を出す(isGoal = 目標の数を落とした)
    void UpdatePracticeConfirm();
    void UpdatePracticeFree();
    void UpdatePracticeEnd();
    void EndPractice();                  // 試し打ちの記録を消して、本番の前の状態に戻す
    void WarpToPlayPosition();           // 崖の前へ移動して、谷のほうを向く
    void UpdateChoiceInput();            // 左右で答えをえらぶ
    void SetChoiceTexts(const wchar_t* left, const wchar_t* right); // 答えの文字を変える
    void SetChoice(int index);           // えらんでいる答えを変える(0 = 左、1 = 右)
    void SetBoxText(const wchar_t* text); // 会話の箱に、会話のほかの文(質問・ひとこと)を出し始める
    void AdvanceText(const wchar_t* text); // 文を1文字ずつ出す(「ピッ」と鳴らしながら)
    void ShowText(const wchar_t* text);  // 今出ている文字数(m_shownChars)までの文を、箱に出す
    void UpdateHeadMark();               // 頭の上の「▼」
    void UpdateModelMotion();            // 息をしているような動き、しゃべる時のはね
    void SetLine(int index);             // 会話の index 番目の文を出し始める
    void FinishTalk();                   // 会話おしまい(試し打ちするか聞く / すぐ本番へ)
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
    FontRender   m_skipFont;            // 「Tab / Yボタン：スキップ」(会話の箱の右上)
    std::vector<const wchar_t*> m_lines; // 今回の会話(難易度で少し変わる)
    int   m_lineIndex = 0;              // 今の文の番号
    float m_shownChars = 0.0f;          // 今、何文字目まで出ているか(1文字ずつ出す)
    float m_talkSoundTimer = 0.0f;      // 次に「ピッ」と鳴らせるまでの時間
    const wchar_t* m_boxText = L"";     // 会話のほかの文(質問・ひとこと)
    wchar_t m_textBuffer[128] = {};

    // 試し打ちするかの答え(会話の箱の中に、横にならべる)
    static constexpr int CHOICE_NUM = 2;
    FontRender   m_choiceFonts[CHOICE_NUM];
    const wchar_t* m_choiceTexts[CHOICE_NUM] = {};   // 今の答えの文字(「試し打ちする / すぐ本番へ」か「はい / いいえ」)
    SpriteRender m_choiceCursor;        // えらんでいる答えの後ろの、金色の帯
    SpriteRender m_choiceGuide;         // 操作の案内(キーの絵 + 「えらぶ」「決定」)
    int   m_choice = 0;                 // 0 = 試し打ちする、1 = すぐ本番へ
    bool  m_isPractice = false;         // 試し打ちをえらんだか
    bool  m_isStickNeutral = true;      // スティックを真ん中に戻したか(倒しっぱなしで何回も動かないように)

    // 試し打ち中の案内(画面の上)
    FontRender m_practiceFont;          // 「試し打ち　凧を5つ落としてみよう　1 / 5」
    FontRender m_practiceSkipFont;      // 「Enter / Yボタン で本番へ」
    float m_practiceEndTimer = 0.0f;    // 試し打ちおしまいの、店主のひとことを出しておく時間

    // 画面を暗くする黒い幕
    SpriteRender m_fade;
    float m_fadeAlpha = 0.0f;

    float m_blinkTimer = 0.0f;          // 点滅用

    Player*     m_player = nullptr;
    GameCamera* m_camera = nullptr;
};
