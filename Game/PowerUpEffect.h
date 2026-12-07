#pragma once

class Player;

// 能力付与(金の凧)の能力の表示
//  もらえる能力は 連射(金色)・散弾(だいだい色)・即着弾(水色)。能力は重ねて使える
//  ・画面の下のまん中に、使っている能力のアイコンをならべる
//    アイコンのまわりの円のゲージが、残り時間で減っていく(下に「散弾 4.2」と名前と秒数)
//  ・もらった瞬間は、そのアイコンがポンと大きく出て、画面のふちが能力の色にパッと光る
//    (前は画面のまん中に大きな文字を出していたが、前が見えなくなるのでやめた)
//  ・能力を使っている間は、画面のふちが能力の色にうすく光る。全部もうすぐ終わる時は点滅する
//  ・「神の羽子板」の時は、3つのアイコンをずっと出す(ゲージは満タンのまま。ふちは光らせない)
//  アイコンの絵は Game/SpriteGen/make_ability_icons.py で作る
//  Game がレティクルなどと一緒に作り、一緒に消す。
//  プレイヤーが能力をもらった回数を見て、増えたら(= 金の凧を倒したら)演出を始める。
class PowerUpEffect : public IGameObject
{
public:
    bool Start();
    void Update();
    void Render(RenderContext& rc);

private:
    void UpdateEdge();                 // 画面のふちの光
    void UpdateIcons();                // 能力のアイコンと円のゲージ

    // 文字を、真ん中(centerX, centerY)にそろえて置く。widthAt1x = 大きさ1の時の文字の幅
    static void PlaceCenter(FontRender& font, float widthAt1x, float centerX, float centerY, float scale);

private:
    static constexpr int EDGE_NUM = 4;          // 上・下・左・右
    static constexpr int ABILITY_NUM = 3;       // 連射・散弾・即着弾(番号 + 1 が Player::AbilityType)
    static constexpr int RING_DOT_NUM = 40;     // 円のゲージの点の数

    Player* m_player = nullptr;
    int     m_prevGrantCount = 0;      // 前のフレームまでに能力をもらった回数
    Vector3 m_color = Vector3(1.0f, 0.8f, 0.2f);   // ふちの光の色(最後にもらった能力の色)
    float   m_time = 0.0f;             // 点滅などに使う時間

    // 画面のふちの光
    float m_edgeAlpha = 0.0f;          // 強さ(0.0〜1.0。なめらかに変える)
    SpriteRender m_edgeOuter[EDGE_NUM];// 細くて濃い
    SpriteRender m_edgeInner[EDGE_NUM];// 太くて薄い(ぼかしの代わり)

    // 能力のアイコン(1つの能力に1つ)
    struct AbilityIcon
    {
        SpriteRender icon;                      // アイコンの絵
        SpriteRender dots[RING_DOT_NUM];        // まわりの円のゲージ(小さな点を円にならべる)
        FontRender   label;                     // 「散弾 4.2」
        float x = 0.0f;                         // 今の横の位置(ならびが変わった時は、なめらかに動かす)
        float popTimer = 0.0f;                  // もらった時の「ポン」の残り時間
        bool  isVisible = false;                // 出しているか
    };
    AbilityIcon m_icons[ABILITY_NUM];

    // 「神の羽子板」の時、アイコンの上に出す文字
    FontRender m_godFont;
    float m_godWidth = 0.0f;
    bool  m_isGodPaddle = false;
};
