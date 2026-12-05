#pragma once

// 操作説明のヒント(ロード画面の下に出す文字)
//  ・見出し「操作方法」の下に、操作の説明を 2行 × 3列 で横にならべる
//  ・左の列の左に「移動」アイコンを出す
class ControlHint
{
public:
    static constexpr int COLUMN_NUM = 3;   // 説明の列の数
    static constexpr int ROW_NUM = 2;      // 説明の行の数

    // left = 左はしの x、top = 見出しの上はしの y(画面の真ん中が 0,0。右と上がプラス)
    // scale = 説明の文字の大きさ
    void Init(float left, float top, float scale);

    // 全体の透明度(0.0〜1.0)
    void SetAlpha(float alpha);

    void Draw(RenderContext& rc);

private:
    FontRender m_headFont;                          // 見出し
    FontRender m_lineFonts[COLUMN_NUM][ROW_NUM];    // 説明
    // 「移動」のアイコン(走る人 + 上下左右の三角)。左の列の左に出す
    //  ※画像は SpriteGen/make_move_icon.ps1 で作る
    SpriteRender m_moveIcon;
};
