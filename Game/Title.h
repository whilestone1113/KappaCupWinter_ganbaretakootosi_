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


};

