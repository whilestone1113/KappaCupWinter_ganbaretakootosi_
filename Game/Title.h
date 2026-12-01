#pragma once
class Title : public IGameObject
{
public:
	bool Start();
	void Update();
	void Render(RenderContext& rc);

private:
	FontRender m_titleFont;
	FontRender m_guideFont;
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


};

