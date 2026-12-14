#pragma once
#include "k2EnginePreCompile.h"

// リザルト画面(背景は習字の半紙、文字は筆文字)
//  上から1行ずつ「ドン!」と文字が出てきて、一番下に合計の得点が出る。
//  そのあと、クリア(難易度で決まる点数以上。GameSettings::GetClearScore())なら赤い「合格」のハンコが押される。
//  さらに得点が高い時は、得点の下に称号が出る(神業 / 極意 / 匠)。
//  9000点以上の時は、賞状っぽい見た目になる(朱色の線と梅・水引の飾りわく + 見出しが「賞状」)。
class Result : public IGameObject
{
public:
    bool Start();
    void Update();
    void Render(RenderContext& rc);

    // ポイントと撃破数は Enemy から読む(次のゲームを始めるまで残っている)

private:
    static constexpr int TYPE_NUM = 4;   // ふつうの凧の種類の数(Enemy::NORMAL_TYPE_NUM)

    // 「ドン!」と出てくる1行
    struct PopText
    {
        FontRender font;
        Vector2 center;        // 出終わった時の中心の位置
        float   scale = 1.0f;  // 出終わった時の大きさ
        float   rotation = 0.0f;
        Vector4 color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
        float   appearTime = 0.0f;  // 画面に来てから何秒で出てくるか
        float   halfWidth = 0.0f;   // 文字の幅の半分(大きさ1の時)
    };

    // 文字を設定する。left = true なら x は左はし、false なら x は真ん中
    void SetupText(PopText& pop, const wchar_t* text, float x, float y, float scale,
        const Vector4& color, bool left);

    // 時間に合わせて、大きさ・色・位置を決める。戻り値 = 今の大きさの倍率(1.0で出終わり)
    float UpdatePop(PopText& pop, float popTime, float startScale, const Vector2& shake);

    // ハンコのわく(4本の線)を、文字に合わせて動かす
    void UpdateStampFrame(float scaleRate, float alpha, const Vector2& shake);

    void PlayDonSound(float volume);

    enum
    {
        enPopTitle,
        enPopLine0,                          // 種類ごとの内訳(TYPE_NUM 行)
        enPopBoss = enPopLine0 + TYPE_NUM,   // ボス
        enPopEscape,                         // 逃した凧(減点)
        enPopPurple,                         // 紫の凧(「神業」だけ。当てたら減点、見逃したら得点)
        enPopDefeat,                         // 合計の撃破数
        enPopScore,                          // 合計の得点(一番下)
        enPopNum
    };

    SpriteRender m_background;     // 半紙
    PopText m_pops[enPopNum];
    PopText m_stamp;               // ハンコの文字
    Vector4 m_stampEdgeColor;      // ハンコの文字のふち(文字を太く見せる)
    SpriteRender m_stampFrame[4];  // ハンコのわく(上・下・左・右)
    Vector2 m_stampFrameHalf;      // わくの大きさの半分(出終わった時)
    PopText m_guide;               // 「Aボタン / クリックでタイトルへ」

    // ---- 賞状(得点が高い時だけ) ----
    void SetupCertificateFrame();                      // 飾りわくを作る
    void UpdateCertificateFrame(const Vector2& shake); // 飾りわくを動かす(ゆれ・ふわっと出る)
    bool m_isCertificate = false;                      // 賞状にするか
    //  飾りわく(朱色の線のわく + 梅・水引・のし)の画像。半紙の上に重ねる
    //  ※画像は SpriteGen/make_certificate_frame.py で作る
    SpriteRender m_certificateFrame;

    // 称号(得点が高い時だけ。ハンコの後に出る)
    PopText m_rank;
    Vector4 m_rankEdgeColor;       // 称号の文字のふち(文字を太く、読みやすくする)
    bool  m_hasRank = false;       // 称号があるか
    float m_rankTime = 0.0f;       // 称号が出る時間
    bool  m_isRankSoundPlayed = false;

    // ごほうびの解放(「難しい」で10000点 →「神業」、「神業」クリア →「神の羽子板」)。案内といっしょに出す
    PopText m_unlock;
    bool  m_hasUnlock = false;

    bool  m_hasPurpleLine = false; // 紫の凧の行を出すか(「神業」だけ)
    bool  m_isClear = false;
    float m_timer = 0.0f;      // 画面に来てからの時間
    float m_stampTime = 0.0f;  // ハンコが押される時間
    float m_guideTime = 0.0f;  // 案内が出る時間(ここから入力を受け付ける)
    int   m_nextSoundIndex = 0;     // 次に音を鳴らす行
    bool  m_isStampSoundPlayed = false;
};
