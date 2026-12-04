#pragma once

// タイトル画面(リザルト画面のスコア票と同じ、習字の半紙 + 筆文字の見た目)
//  ・背景は半紙(Assets/sprite/hanshi.DDS)
//  ・文字は墨色の筆文字。えらんでいる難易度は朱色
//  ・ゲーム名の横の朱色のハンコ「冬」は、今は出していない(Title::Render)
class Title : public IGameObject
{
public:
	bool Start();
	void Update();
	void Render(RenderContext& rc);

private:
	SpriteRender m_background;        // 半紙
	SpriteRender m_ruleLine;          // ゲーム名の下の、墨の線
	SpriteRender m_stampFrame[4];     // ハンコのわく(上・下・左・右)

	FontRender m_subTitleFont;        // 「がんばれ」
	FontRender m_titleFont;           // 「凧落とし」
	FontRender m_stampFont;           // ハンコの文字「冬」
	FontRender m_guideFont;           // 「Aボタン / クリックで はじめる」(点滅)
	FontRender m_settingsGuideFont;   // 「ESC / START : 設定」

	// ---- 難易度えらび(かんたん / 難しい) ----
	void UpdateDifficultySelect();    // 入力で難易度をえらぶ
	void ApplyDifficultyLook();       // えらんでいる方を目立たせる
	FontRender m_easyFont;            // 「かんたん」
	FontRender m_hardFont;            // 「難しい」
	FontRender m_difficultyInfoFont;  // えらんでいる難易度の説明
	FontRender m_selectGuideFont;     // 「A D / 十字キー : 難易度をえらぶ」
	bool m_prevLeft = false;          // 前のフレームで左を押していたか(押した瞬間を調べる用)
	bool m_prevRight = false;

	// ---- やめるボタン(右下) ----
	void UpdateQuitHover();           // マウスが乗っているか調べる
	void ApplyQuitLook();             // 乗っている時は目立たせる
	void QuitGame();                  // ゲームを終わる
	FontRender m_quitFont;            // 「やめる」
	bool m_isQuitHover = false;       // マウスが乗っているか

	float m_timer = 0.0f;             // 案内の点滅用
};
