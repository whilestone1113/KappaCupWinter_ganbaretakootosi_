#pragma once

// 操作説明のヒント(画面の左下に出す文字)
//  ・ロード画面とゲーム画面の両方で使う
//  ・見出し「操作方法」と、操作の説明を何行か左そろえで並べる
class ControlHint
{
public:
    // left = 左はしの x、top = 見出しの上はしの y(画面の真ん中が 0,0。右と上がプラス)
    // scale = 説明の文字の大きさ
    void Init(float left, float top, float scale);

    // 全体の透明度(0.0〜1.0)
    void SetAlpha(float alpha);

    void Draw(RenderContext& rc);

private:
    static constexpr int LINE_NUM = 4;   // 説明の行数

    FontRender m_headFont;               // 見出し
    FontRender m_lineFonts[LINE_NUM];    // 説明
};
