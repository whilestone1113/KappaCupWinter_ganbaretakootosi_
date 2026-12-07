#include "stdafx.h"
#include "PowerUpEffect.h"
#include "Player.h"
#include "GameSettings.h"

namespace
{
    const char* WHITE_TEXTURE = "Assets/sprite/white.DDS";
    const float DELTA_TIME = 1.0f / 60.0f;
    const float PI = 3.14159265f;

    // 文字の幅(大きさ1の時)。全角1文字 ≒ 44、半角1文字 ≒ 22。高さの半分 ≒ 22
    const float FULL_WIDTH_CHAR = 44.0f;
    const float HALF_WIDTH_CHAR = 22.0f;
    const float FONT_HALF_HEIGHT = 22.0f;

    // ---- 画面のふちの光 ----
    const float EDGE_OUTER_SIZE = 18.0f;  // 細くて濃い方の太さ
    const float EDGE_INNER_SIZE = 70.0f;  // 太くて薄い方の太さ
    const float BLINK_TIME = 1.5f;        // 残りがこの秒数を切ったら点滅する

    // ---- 能力のアイコン(画面の下のまん中に、横にならべる) ----
    //  画面の真ん中が 0,0。右と上がプラス。左下には移動・射撃、右下には撃墜数のアイコンがある
    const char* ICON_TEXTURES[] = {
        "Assets/sprite/icon_ability_rapid.DDS",     // 連射
        "Assets/sprite/icon_ability_shotgun.DDS",   // 散弾
        "Assets/sprite/icon_ability_hitscan.DDS",   // 即着弾
    };
    const float ICON_SIZE = 110.0f;       // アイコンの大きさ
    const float ICON_Y = -395.0f;         // アイコンのまん中の高さ
    const float ICON_GAP = 150.0f;        // アイコンとアイコンの間(まん中どうし)
    const float ICON_MOVE_FOLLOW = 0.2f;  // ならびが変わった時に動く速さ(1フレームで残りの何割)
    // 円のゲージ: アイコンの絵の円(半径 120 / 256)の上に、点をならべる
    const float RING_RADIUS = ICON_SIZE * 120.0f / 256.0f;
    const float RING_DOT_SIZE = 5.0f;
    const float LABEL_Y = ICON_Y - 78.0f; // 「散弾 4.2」のまん中の高さ(アイコンの下)
    const float LABEL_SCALE = 0.55f;
    // もらった時の「ポン」: 大きく出てから、少し行きすぎて元の大きさにもどる
    const float POP_TIME = 0.45f;
    const float POP_SCALE = 1.9f;
    // 「神の羽子板」の文字(アイコンの上)
    const wchar_t* GOD_PADDLE_TEXT = L"神の羽子板";
    const float GOD_FONT_Y = ICON_Y + 82.0f;
    const float GOD_FONT_SCALE = 0.6f;

    // 文字の幅(大きさ1の時)をだいたいで計算する
    float EstimateWidth(const wchar_t* text)
    {
        float width = 0.0f;
        for (const wchar_t* c = text; *c != L'\0'; c++)
        {
            width += (*c < 0x100) ? HALF_WIDTH_CHAR : FULL_WIDTH_CHAR;
        }
        return width;
    }

    // 文字は、色に透明度を掛けておく(文字の描画は色と透明度を掛け合わせた値を使うため)
    Vector4 FontColor(float r, float g, float b, float alpha)
    {
        return Vector4(r * alpha, g * alpha, b * alpha, alpha);
    }

    // 円のゲージの i 番目の点の角度(度)。真上から時計回り
    float RingDotDeg(int i, int num)
    {
        return 90.0f - ((float)i + 0.5f) * 360.0f / (float)num;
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
            edge[i].SetMulColor(Vector4(m_color.x, m_color.y, m_color.z, 0.0f));
            edge[i].Update();
        }
    }

    // 能力のアイコンと、円のゲージの点
    const Vector4 shadow(0.0f, 0.0f, 0.0f, 1.0f);
    for (int a = 0; a < ABILITY_NUM; a++)
    {
        AbilityIcon& icon = m_icons[a];
        icon.icon.Init(ICON_TEXTURES[a], ICON_SIZE, ICON_SIZE);
        icon.icon.SetPivot(Vector2(0.5f, 0.5f));
        for (int i = 0; i < RING_DOT_NUM; i++)
        {
            SpriteRender& dot = icon.dots[i];
            dot.Init(WHITE_TEXTURE, RING_DOT_SIZE, RING_DOT_SIZE);
            dot.SetPivot(Vector2(0.5f, 0.5f));
            // 四角を円の向きに合わせて回す(角がそろって、なめらかな円に見える)
            Quaternion rot;
            rot.SetRotationDegZ(RingDotDeg(i, RING_DOT_NUM));
            dot.SetRotation(rot);
        }
        icon.label.SetShadowParam(true, 2.0f, shadow);
        icon.label.SetText(L"");
    }

    m_godFont.SetShadowParam(true, 2.0f, shadow);
    m_godFont.SetText(GOD_PADDLE_TEXT);
    m_godWidth = EstimateWidth(GOD_PADDLE_TEXT);

    if (m_player != nullptr)
    {
        m_prevGrantCount = m_player->GetAbilityGrantCount();
    }
    return true;
}

void PowerUpEffect::Update()
{
    // 設定画面が開いている間などは、今の見た目のまま止める
    if (GameSettings::IsGameStopped() || m_player == nullptr)
    {
        return;
    }
    m_time += DELTA_TIME;

    // 能力をもらった回数が増えた = 金の凧を倒した(能力を使っている途中にもう1体倒した時も)
    //  そのアイコンを「ポン」と出して、画面のふちを一気に光らせる
    if (m_player->GetAbilityGrantCount() != m_prevGrantCount)
    {
        m_prevGrantCount = m_player->GetAbilityGrantCount();
        int index = (int)m_player->GetLastGrantedAbility() - 1;
        if (index >= 0 && index < ABILITY_NUM)
        {
            m_icons[index].popTimer = POP_TIME;
        }
        m_edgeAlpha = 1.0f;
    }

    UpdateEdge();
    UpdateIcons();
}

void PowerUpEffect::UpdateEdge()
{
    // ふちの光は、使える能力の中で最後にもらった能力の色
    //  点滅は、使える能力が全部もうすぐ終わる時(一番長く残っている能力の残りが少ない時)
    //  「神の羽子板」の時は、能力がずっと続くので光らせない
    m_isGodPaddle = GameSettings::IsOneShotOn();
    Player::AbilityType latest = Player::enAbility_None;
    float longest = 0.0f;
    if (m_isGodPaddle == false)
    {
        latest = m_player->GetLatestActiveAbility();
        for (int i = Player::enAbility_None + 1; i < Player::enAbility_Num; i++)
        {
            longest = fmaxf(longest, m_player->GetAbilityTimer((Player::AbilityType)i));
        }
    }
    const bool isActive = (latest != Player::enAbility_None);
    if (isActive)
    {
        m_color = Player::GetAbilityColor(latest);
    }

    // もらった直後(1.0)から、ふだんの明るさ(0.6)へなめらかに落ち着く。能力が終わったら消える
    float target = isActive ? 0.6f : 0.0f;
    m_edgeAlpha += (target - m_edgeAlpha) * 0.08f;

    float pulse = 0.5f + 0.5f * sinf(m_time * 8.0f);
    float strength = m_edgeAlpha * (0.6f + 0.4f * pulse);
    if (isActive && longest < BLINK_TIME && sinf(m_time * 30.0f) < 0.0f)
    {
        strength *= 0.25f;
    }

    for (int i = 0; i < EDGE_NUM; i++)
    {
        m_edgeOuter[i].SetMulColor(Vector4(m_color.x, m_color.y, m_color.z, 0.55f * strength));
        m_edgeOuter[i].Update();
        m_edgeInner[i].SetMulColor(Vector4(m_color.x, m_color.y, m_color.z, 0.18f * strength));
        m_edgeInner[i].Update();
    }
}

void PowerUpEffect::UpdateIcons()
{
    // 出すアイコンを決めて(連射・散弾・即着弾の順)、画面の下のまん中にそろえてならべる
    int visibleNum = 0;
    for (int a = 0; a < ABILITY_NUM; a++)
    {
        Player::AbilityType type = (Player::AbilityType)(a + 1);
        m_icons[a].isVisible = m_player->HasAbility(type);   // 「神の羽子板」の時は全部
        if (m_icons[a].isVisible)
        {
            visibleNum++;
        }
    }

    const bool blinkOff = (sinf(m_time * 30.0f) < 0.0f);
    int slot = 0;
    for (int a = 0; a < ABILITY_NUM; a++)
    {
        AbilityIcon& icon = m_icons[a];
        if (icon.isVisible == false)
        {
            icon.popTimer = 0.0f;
            continue;
        }
        Player::AbilityType type = (Player::AbilityType)(a + 1);
        const Vector3 color = Player::GetAbilityColor(type);

        // 横の位置: 出ているアイコンの数で、まん中にそろえる
        //  新しく出たアイコン(ポンの最初)はその場所にすぐ置き、ほかはなめらかに動かす
        float targetX = ((float)slot - (float)(visibleNum - 1) * 0.5f) * ICON_GAP;
        if (icon.popTimer >= POP_TIME - DELTA_TIME * 0.5f)
        {
            icon.x = targetX;
        }
        icon.x += (targetX - icon.x) * ICON_MOVE_FOLLOW;
        slot++;

        // もらった時の「ポン」(大きい所から縮んで、少し行きすぎてから止まる)と、白い光
        float scale = 1.0f;
        float flash = 0.0f;
        if (icon.popTimer > 0.0f)
        {
            icon.popTimer -= DELTA_TIME;
            if (icon.popTimer < 0.0f) { icon.popTimer = 0.0f; }
            float t = 1.0f - icon.popTimer / POP_TIME;            // 0.0 → 1.0
            float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
            scale = POP_SCALE + (1.0f - POP_SCALE) * ease;
            scale -= 0.12f * sinf(t * PI) * t;                  // 少し小さくなりすぎてから止まる
            flash = (1.0f - t) * (1.0f - t);
        }

        icon.icon.SetPosition(Vector3(icon.x, ICON_Y, 0.0f));
        icon.icon.SetScale(Vector3(scale, scale, 1.0f));
        icon.icon.Update();

        // ---- 円のゲージ(真上から時計回りに減っていく) ----
        float timer = m_player->GetAbilityTimer(type);
        float rate = 1.0f;
        if (m_isGodPaddle == false)
        {
            rate = timer / Player::GetAbilityTime(type);
            if (rate > 1.0f) { rate = 1.0f; }
        }
        int lit = (int)ceilf(rate * (float)RING_DOT_NUM);
        // もうすぐ終わる時は点滅
        float litAlpha = (m_isGodPaddle == false && timer < BLINK_TIME && blinkOff) ? 0.3f : 1.0f;
        Vector4 litColor(
            color.x + (1.0f - color.x) * flash,
            color.y + (1.0f - color.y) * flash,
            color.z + (1.0f - color.z) * flash,
            litAlpha);
        const Vector4 emptyColor(0.0f, 0.0f, 0.0f, 0.35f);
        const float radius = RING_RADIUS * scale;
        for (int i = 0; i < RING_DOT_NUM; i++)
        {
            float rad = RingDotDeg(i, RING_DOT_NUM) * PI / 180.0f;
            SpriteRender& dot = icon.dots[i];
            dot.SetPosition(Vector3(icon.x + cosf(rad) * radius, ICON_Y + sinf(rad) * radius, 0.0f));
            dot.SetScale(Vector3(scale, scale, 1.0f));
            // 残っているのは、時計回りの終わりの側(真上から減っていく)
            dot.SetMulColor(i >= RING_DOT_NUM - lit ? litColor : emptyColor);
            dot.Update();
        }

        // ---- 下の文字: 「散弾 4.2」(「神の羽子板」の時は名前だけ) ----
        wchar_t text[32];
        if (m_isGodPaddle)
        {
            swprintf_s(text, L"%s", Player::GetAbilityName(type));
        }
        else
        {
            swprintf_s(text, L"%s %.1f", Player::GetAbilityName(type), timer);
        }
        icon.label.SetText(text);
        icon.label.SetColor(FontColor(color.x, color.y, color.z, 1.0f));
        PlaceCenter(icon.label, EstimateWidth(text), icon.x, LABEL_Y, LABEL_SCALE);
    }

    // 「神の羽子板」の文字(金色にゆっくり光る)
    if (m_isGodPaddle)
    {
        float shine = 0.5f + 0.5f * sinf(m_time * 3.0f);
        m_godFont.SetColor(FontColor(1.0f, 0.8f + 0.15f * shine, 0.25f + 0.35f * shine, 1.0f));
        PlaceCenter(m_godFont, m_godWidth, 0.0f, GOD_FONT_Y, GOD_FONT_SCALE);
    }
}

void PowerUpEffect::Render(RenderContext& rc)
{
    // ふちの光(能力が終わった後も、消えきるまでは描く)
    if (m_edgeAlpha > 0.01f)
    {
        for (int i = 0; i < EDGE_NUM; i++)
        {
            m_edgeInner[i].Draw(rc);
            m_edgeOuter[i].Draw(rc);
        }
    }

    for (AbilityIcon& icon : m_icons)
    {
        if (icon.isVisible == false)
        {
            continue;
        }
        icon.icon.Draw(rc);
        for (SpriteRender& dot : icon.dots)
        {
            dot.Draw(rc);
        }
        icon.label.Draw(rc);
    }

    if (m_isGodPaddle)
    {
        m_godFont.Draw(rc);
    }
}
