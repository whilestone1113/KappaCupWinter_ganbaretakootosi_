#include "stdafx.h"
#include "ControlHint.h"

namespace
{
    // 画像(SpriteGen/make_loading_controls.py で作る。大きさは画像と同じにする)
    const char* IMAGE_TEXTURE = "Assets/sprite/loading_controls.DDS";
    const float IMAGE_WIDTH = 922.0f;
    const float IMAGE_HEIGHT = 194.0f;
    // この大きさの時に、画像と同じ大きさで出す(ロード画面は 0.7 を渡している)
    const float HINT_BASE_SCALE = 0.7f;
}

void ControlHint::Init(float left, float top, float scale)
{
    const float rate = scale / HINT_BASE_SCALE;
    m_image.Init(IMAGE_TEXTURE, IMAGE_WIDTH * rate, IMAGE_HEIGHT * rate);
    m_image.SetPivot(Vector2(0.0f, 1.0f));   // 左上を基準にする
    m_image.SetPosition(Vector3(left, top, 0.0f));
    SetAlpha(1.0f);
}

void ControlHint::SetAlpha(float alpha)
{
    m_image.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
    m_image.Update();
}

void ControlHint::Draw(RenderContext& rc)
{
    m_image.Draw(rc);
}
