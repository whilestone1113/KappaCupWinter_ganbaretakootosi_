#pragma once

class Player;

// 能力付与(金の凧)を倒した時の演出
//  ・倒した瞬間 : 画面が金色に光り、「連射パワーアップ！」の文字がドンと出る
//  ・連射中     : 画面のふちが金色に光り続け、下に残り時間のゲージが出る
//                 (残りが少なくなると、ふちが点滅して終わりが近いと分かる)
//  Game がレティクルなどと一緒に作り、一緒に消す。
//  プレイヤーの連射の残り時間を見て、増えたら(= 金の凧を倒したら)演出を始める。
class PowerUpEffect : public IGameObject
{
public:
    bool Start();
    void Update();
    void Render(RenderContext& rc);

private:
    void StartBurst();                 // 倒した瞬間の演出を始める
    void UpdateBurst();                // 倒した瞬間の演出(光と大きな文字)
    void UpdateRapidHud(float rapidTimer, float rapidTime);   // 連射中のふちの光とゲージ

    // 文字を、真ん中(centerX, centerY)にそろえて置く。widthAt1x = 大きさ1の時の文字の幅
    static void PlaceCenter(FontRender& font, float widthAt1x, float centerX, float centerY, float scale);

private:
    static constexpr int EDGE_NUM = 4;   // 上・下・左・右

    Player* m_player = nullptr;
    float   m_prevRapidTimer = 0.0f;   // 前のフレームの連射の残り時間
    float   m_time = 0.0f;             // 点滅などに使う時間

    // 倒した瞬間の演出
    float m_burstTimer = 0.0f;         // 始まってからの時間
    bool  m_isBurst = false;           // 演出中か
    SpriteRender m_flash;              // 画面全体の金色の光
    FontRender   m_bigFont;            // 「連射パワーアップ！」
    FontRender   m_subFont;            // 「5秒間 撃ち放題！」

    // 連射中の演出
    float m_edgeAlpha = 0.0f;          // ふちの光の強さ(0.0〜1.0。なめらかに変える)
    SpriteRender m_edgeOuter[EDGE_NUM];// ふちの光(細くて濃い)
    SpriteRender m_edgeInner[EDGE_NUM];// ふちの光(太くて薄い。ぼかしの代わり)
    SpriteRender m_gaugeBack;          // 残り時間ゲージの下地
    SpriteRender m_gaugeFill;          // 残り時間ゲージの中身
    FontRender   m_gaugeFont;          // 「RAPID FIRE 4.2」
    bool  m_isRapid = false;           // 連射中か(ゲージを出すか)
};
