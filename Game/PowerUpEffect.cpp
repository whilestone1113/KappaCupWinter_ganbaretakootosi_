#include "stdafx.h"
#include "PowerUpEffect.h"
#include "Player.h"
#include "GameSettings.h"

namespace
{
    const char* WHITE_TEXTURE = "Assets/sprite/white.DDS";
    const float DELTA_TIME = 1.0f / 60.0f;

    // 金色
    const float GOLD_R = 1.0f;
    const float GOLD_G = 0.8f;
    const float GOLD_B = 0.2f;

    // 文字の幅(大きさ1の時)。全角1文字 ≒ 44、半角1文字 ≒ 22。高さの半分 ≒ 22
    const float FULL_WIDTH_CHAR = 44.0f;
    const float HALF_WIDTH_CHAR = 22.0f;
    const float FONT_HALF_HEIGHT = 22.0f;

    // ---- 倒した瞬間の演出 ----
    const float BURST_TIME = 1.6f;        // 全体の長さ(秒)
    const float FLASH_TIME = 0.35f;       // 画面が光っている時間(秒)
    const float FLASH_ALPHA = 0.55f;      // 光の強さ
    const float POP_TIME = 0.25f;         // 文字が大きい所から縮んでくる時間(秒)
    const float BIG_START_SCALE = 3.0f;   // 文字の最初の大きさ
    const float BIG_SCALE = 1.6f;         // 文字の落ち着いた大きさ
    const float FADE_START = 1.1f;        // ここから文字が消え始める(秒)
    const float BIG_CENTER_Y = 130.0f;    // 文字の中心の高さ(レティクルにかぶらないよう上め)
    const wchar_t* BIG_TEXT = L"連射パワーアップ！";   // 全角9文字

    // ---- 連射中の演出 ----
    const float EDGE_OUTER_SIZE = 18.0f;  // ふちの光(濃い方)の太さ
    const float EDGE_INNER_SIZE = 70.0f;  // ふちの光(薄い方)の太さ
    const float BLINK_TIME = 1.5f;        // 残りがこの秒数を切ったら点滅する
    // 残り時間ゲージは、画面の真ん中(ねらう所)の少し下に出す。
    //  ねらいながら目に入るので、連射中だと分かりやすい
    const float GAUGE_WIDTH = 360.0f;
    const float GAUGE_HEIGHT = 14.0f;
    const float GAUGE_Y = -190.0f;
    const float GAUGE_FONT_Y = GAUGE_Y - 38.0f;   // 文字はゲージの下(予測線にかぶらないように)
    const float GAUGE_FONT_SCALE = 0.75f;

    // 文字は、色に透明度を掛けておく(文字の描画は色と透明度を掛け合わせた値を使うため)
    Vector4 FontColor(float r, float g, float b, float alpha)
    {
        return Vector4(r * alpha, g * alpha, b * alpha, alpha);
    }
}

void PowerUpEffect::PlaceCenter(FontRender& font, float widthAt1x, float centerX, float centerY, float scale)
{
    // 文字の位置は「左上」なので、幅と高さの半分だけずらす
    font.SetScale(scale);
    font.SetPosition(Vector3(centerX - widthAt1x * scale * 0.5f, centerY + FONT_HALF_HEIGHT * scale, 0.0f));
}

bool PowerUpEffect::Start()
{
    m_player = FindGO<Player>("player");

    // 画面全体の光
    m_flash.Init(WHITE_TEXTURE, (float)UI_SPACE_WIDTH, (float)UI_SPACE_HEIGHT);
    m_flash.SetPivot(Vector2(0.5f, 0.5f));
    m_flash.SetPosition(Vector3::Zero);
    m_flash.Update();

    // 画面のふちの光(上・下・左・右)
    const float halfW = (float)UI_SPACE_WIDTH * 0.5f;
    const float halfH = (float)UI_SPACE_HEIGHT * 0.5f;
    const float sizes[2] = { EDGE_OUTER_SIZE, EDGE_INNER_SIZE };
    SpriteRender* layers[2] = { m_edgeOuter, m_edgeInner };
    for (int layer = 0; layer < 2; layer++)
    {
        float t = sizes[layer];
        SpriteRender* edge = layers[layer];
        edge[0].Init(WHITE_TEXTURE, (float)UI_SPACE_WIDTH, t);   // 上
        edge[0].SetPosition(Vector3(0.0f, halfH - t * 0.5f, 0.0f));
        edge[1].Init(WHITE_TEXTURE, (float)UI_SPACE_WIDTH, t);   // 下
        edge[1].SetPosition(Vector3(0.0f, -halfH + t * 0.5f, 0.0f));
        edge[2].Init(WHITE_TEXTURE, t, (float)UI_SPACE_HEIGHT);  // 左
        edge[2].SetPosition(Vector3(-halfW + t * 0.5f, 0.0f, 0.0f));
        edge[3].Init(WHITE_TEXTURE, t, (float)UI_SPACE_HEIGHT);  // 右
        edge[3].SetPosition(Vector3(halfW - t * 0.5f, 0.0f, 0.0f));
        for (int i = 0; i < EDGE_NUM; i++)
        {
            edge[i].SetPivot(Vector2(0.5f, 0.5f));
            edge[i].SetMulColor(Vector4(GOLD_R, GOLD_G, GOLD_B, 0.0f));
            edge[i].Update();
        }
    }

    // 残り時間ゲージ
    m_gaugeBack.Init(WHITE_TEXTURE, GAUGE_WIDTH + 8.0f, GAUGE_HEIGHT + 8.0f);
    m_gaugeBack.SetPivot(Vector2(0.5f, 0.5f));
    m_gaugeBack.SetPosition(Vector3(0.0f, GAUGE_Y, 0.0f));
    m_gaugeBack.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 0.55f));
    m_gaugeBack.Update();

    m_gaugeFill.Init(WHITE_TEXTURE, GAUGE_WIDTH, GAUGE_HEIGHT);
    m_gaugeFill.SetPivot(Vector2(0.0f, 0.5f));   // 左端を基準に、右から減っていく
    m_gaugeFill.SetPosition(Vector3(-GAUGE_WIDTH * 0.5f, GAUGE_Y, 0.0f));
    m_gaugeFill.SetMulColor(Vector4(GOLD_R, GOLD_G, GOLD_B, 1.0f));
    m_gaugeFill.Update();

    // 文字(読みやすいように影を付ける)
    const Vector4 shadow(0.0f, 0.0f, 0.0f, 1.0f);
    m_bigFont.SetText(BIG_TEXT);
    m_bigFont.SetShadowParam(true, 3.0f, shadow);
    m_subFont.SetShadowParam(true, 2.0f, shadow);
    m_gaugeFont.SetShadowParam(true, 2.0f, shadow);
    m_gaugeFont.SetText(L"");

    // 連射の秒数は Player に合わせる
    wchar_t text[64];
    swprintf_s(text, L"%d秒間 連射できる！", (int)Player::RAPID_FIRE_TIME);
    m_subFont.SetText(text);

    return true;
}

void PowerUpEffect::Update()
{
    // 設定画面が開いている間などは、今の見た目のまま止める
    if (GameSettings::IsGameStopped())
    {
        return;
    }
    m_time += DELTA_TIME;

    float rapidTimer = 0.0f;
    if (m_player != nullptr)
    {
        rapidTimer = m_player->GetRapidFireTimer();
    }

    // 連射の残り時間が増えた = 金の凧を倒した(連射中にもう1体倒した時も)
    if (rapidTimer > m_prevRapidTimer + 0.5f)
    {
        StartBurst();
    }
    m_prevRapidTimer = rapidTimer;

    UpdateBurst();
    UpdateRapidHud(rapidTimer, Player::RAPID_FIRE_TIME);
}

void PowerUpEffect::StartBurst()
{
    m_isBurst = true;
    m_burstTimer = 0.0f;
    m_edgeAlpha = 1.0f;   // ふちも一気に光らせる
}

void PowerUpEffect::UpdateBurst()
{
    if (m_isBurst == false)
    {
        return;
    }
    m_burstTimer += DELTA_TIME;
    if (m_burstTimer >= BURST_TIME)
    {
        m_isBurst = false;
        return;
    }
    float t = m_burstTimer;

    // ---- 画面全体の光: パッと光って、すぐ消える ----
    float flash = 0.0f;
    if (t < FLASH_TIME)
    {
        float a = 1.0f - t / FLASH_TIME;
        flash = FLASH_ALPHA * a * a;
    }
    m_flash.SetMulColor(Vector4(1.0f, 0.9f, 0.5f, flash));
    m_flash.Update();

    // ---- 大きな文字: 大きい所からドンと縮んで、少し跳ねて止まる ----
    float scale = BIG_SCALE;
    if (t < POP_TIME)
    {
        float a = t / POP_TIME;
        float ease = 1.0f - (1.0f - a) * (1.0f - a) * (1.0f - a);
        scale = BIG_START_SCALE + (BIG_SCALE - BIG_START_SCALE) * ease;
    }
    else
    {
        // 止まった後も、少しだけドクドク脈打つ
        scale = BIG_SCALE * (1.0f + 0.04f * sinf((t - POP_TIME) * 12.0f) * expf(-(t - POP_TIME) * 3.0f));
    }

    // 消える時は、少し上にのぼりながら消える
    float alpha = 1.0f;
    float rise = 0.0f;
    if (t > FADE_START)
    {
        float a = (t - FADE_START) / (BURST_TIME - FADE_START);
        alpha = 1.0f - a;
        rise = 40.0f * a;
    }
    // 金色と白が入れかわって、キラキラして見えるようにする
    float shine = 0.5f + 0.5f * sinf(t * 25.0f);
    m_bigFont.SetColor(FontColor(1.0f, GOLD_G + (1.0f - GOLD_G) * shine, GOLD_B + (1.0f - GOLD_B) * shine, alpha));
    PlaceCenter(m_bigFont, FULL_WIDTH_CHAR * 9.0f, 0.0f, BIG_CENTER_Y + rise, scale);

    // ---- 小さな文字: 大きな文字の少し後に、下に出る ----
    float subAlpha = 0.0f;
    if (t > POP_TIME)
    {
        subAlpha = fminf(1.0f, (t - POP_TIME) / 0.15f) * alpha;
    }
    m_subFont.SetColor(FontColor(1.0f, 1.0f, 1.0f, subAlpha));
    // 「5秒間 連射できる！」 = 半角2文字 + 全角8文字くらい
    PlaceCenter(m_subFont, HALF_WIDTH_CHAR * 2.0f + FULL_WIDTH_CHAR * 8.0f, 0.0f, BIG_CENTER_Y - 85.0f + rise, 0.9f);
}

void PowerUpEffect::UpdateRapidHud(float rapidTimer, float rapidTime)
{
    m_isRapid = (rapidTimer > 0.0f);

    // ---- ふちの光: 連射中は脈打つように光り続ける ----
    // 倒した直後(1.0)から、ふだんの明るさ(0.6)へなめらかに落ち着く。連射が終わったら消える
    float target = m_isRapid ? 0.6f : 0.0f;
    m_edgeAlpha += (target - m_edgeAlpha) * 0.08f;

    float pulse = 0.5f + 0.5f * sinf(m_time * 8.0f);
    float strength = m_edgeAlpha * (0.6f + 0.4f * pulse);

    // 残りが少ない時は点滅させて、終わりが近いことを知らせる
    if (m_isRapid && rapidTimer < BLINK_TIME && sinf(m_time * 30.0f) < 0.0f)
    {
        strength *= 0.25f;
    }

    for (int i = 0; i < EDGE_NUM; i++)
    {
        m_edgeOuter[i].SetMulColor(Vector4(GOLD_R, GOLD_G, GOLD_B, 0.55f * strength));
        m_edgeOuter[i].Update();
        m_edgeInner[i].SetMulColor(Vector4(GOLD_R, GOLD_G, GOLD_B, 0.18f * strength));
        m_edgeInner[i].Update();
    }

    if (m_isRapid == false)
    {
        return;
    }

    // ---- 残り時間ゲージ ----
    float rate = rapidTimer / rapidTime;
    if (rate > 1.0f) { rate = 1.0f; }
    m_gaugeFill.SetScale(Vector3(rate, 1.0f, 1.0f));
    m_gaugeFill.Update();

    wchar_t text[64];
    swprintf_s(text, L"%.1f", rapidTimer);   // 残りの秒数だけ出す(前は「RAPID FIRE  1.4」)
    m_gaugeFont.SetText(text);
    m_gaugeFont.SetColor(FontColor(GOLD_R, GOLD_G, GOLD_B, 1.0f));
    PlaceCenter(m_gaugeFont, HALF_WIDTH_CHAR * (float)wcslen(text), 0.0f, GAUGE_FONT_Y, GAUGE_FONT_SCALE);
}

void PowerUpEffect::Render(RenderContext& rc)
{
    // ふちの光(連射が終わった後も、消えきるまでは描く)
    if (m_edgeAlpha > 0.01f)
    {
        for (int i = 0; i < EDGE_NUM; i++)
        {
            m_edgeInner[i].Draw(rc);
            m_edgeOuter[i].Draw(rc);
        }
    }

    if (m_isRapid)
    {
        m_gaugeBack.Draw(rc);
        m_gaugeFill.Draw(rc);
        m_gaugeFont.Draw(rc);
    }

    if (m_isBurst)
    {
        m_flash.Draw(rc);
        m_bigFont.Draw(rc);
        m_subFont.Draw(rc);
    }
}
