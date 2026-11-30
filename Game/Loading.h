#pragma once

// ロード画面
//  ・タイトルからインゲームに進む時に出す
//  ・先にロード画面を1回表示してから Game を作る(読み込み中は画面が止まるため)
//  ・読み込みが全部終わったら、フェードアウトして消える
class Loading : public IGameObject
{
public:
    bool Start();
    void Update();
    void Render(RenderContext& rc);

private:
    void ApplyAlpha(float alpha);   // 全体の透明度を変える

private:
    SpriteRender m_background;      // 背景(画面全体)
    FontRender   m_titleFont;       // NOW LOADING...
    FontRender   m_messageFont;     // ひとこと
    FontRender   m_guideHeadFont;   // 操作方法の見出し
    FontRender   m_guideFont1;      // 操作方法1行目
    FontRender   m_guideFont2;      // 操作方法2行目

    int   m_frame = 0;              // ロード画面が出てからのフレーム数
    bool  m_isGameCreated = false;  // Gameを作ったか
    int   m_framesAfterCreate = 0;  // Gameを作ってからのフレーム数
    float m_alpha = 1.0f;           // 透明度(1.0 = 見える、0.0 = 消える)
};
