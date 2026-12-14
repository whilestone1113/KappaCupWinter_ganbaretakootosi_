#pragma once

// 操作説明のヒント(ロード画面の左下に出す)
//  ・「操作方法」の見出しと、キー・マウスの絵 + 説明(2行 × 3列)を、1枚の画像にしてある
//    ※画像は SpriteGen/make_loading_controls.py で作る(タイトル画面の操作案内と同じ見た目)
class ControlHint
{
public:
    // left = 左はしの x、top = 上はしの y(画面の真ん中が 0,0。右と上がプラス)
    // scale = 大きさ(HINT_BASE_SCALE の時に、画像と同じ大きさ)
    void Init(float left, float top, float scale);

    // 全体の透明度(0.0〜1.0)
    void SetAlpha(float alpha);

    void Draw(RenderContext& rc);

private:
    SpriteRender m_image;
};
