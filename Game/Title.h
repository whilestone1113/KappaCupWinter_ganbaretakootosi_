#pragma once

#include <random>

class MainMap;

// タイトル画面
//  ・背景は 3D の崖(ゲームと同じマップ)。崖の上から雲海を見わたし、雲海の中から凧が何体も上がってくる
//  ・文字は墨色の筆文字(背景の上でも読めるように、クリーム色のふちどり)。えらんでいる難易度は朱色
//  ・ゲーム名の横の朱色のハンコ「冬」は、今は出していない(Title::Render)
class Title : public IGameObject
{
public:
	~Title();
	// 読み込みは何フレームかに分けて行う(TitleLoading のゲージが進むように)。終わるまで false を返す
	bool Start();
	float GetLoadProgress() const { return (float)m_loadStep / (float)LOAD_STEP_NUM; }
	bool  IsLoaded() const { return m_loadStep >= LOAD_STEP_NUM; }
	void Update();
	void Render(RenderContext& rc);

private:
	static constexpr int LOAD_STEP_NUM = 4;
	int  m_loadStep = 0;              // 読み込みの段(0:音と設定 1:マップ 2:空と凧 3:文字)
	void InitUi();                    // 文字などを作る(読み込みの最後)

	// ---- 背景の 3D(崖と、上がっていく凧) ----
	void InitScene();
	void UpdateScene();               // 凧を上げて、カメラをゆっくり動かす
	void DeleteScene();               // マップと空を消す(タイトルをぬける時)
	struct TitleKite
	{
		ModelRender model;
		Vector3 position;             // 今の位置(y が上がっていく)
		float speed = 200.0f;         // 上がる速さ(cm/秒)
		float phase = 0.0f;           // ゆれのずれ
	};
	void ResetKite(TitleKite& kite, bool isFirst);   // 凧を谷の下(または、最初はばらばらの高さ)に置きなおす
	static constexpr int KITE_NUM = 10;
	TitleKite  m_kites[KITE_NUM];
	MainMap*   m_map = nullptr;
	SkyCube*   m_sky = nullptr;
	std::mt19937 m_rand{ std::random_device{}() };

	SpriteRender m_ruleLine;          // ゲーム名の下の、墨の線
	SpriteRender m_stampFrame[4];     // ハンコのわく(上・下・左・右)

	FontRender m_subTitleFont;        // 「がんばれ」
	FontRender m_titleFont;           // 「凧落とし」
	FontRender m_stampFont;           // ハンコの文字「冬」
	FontRender m_guideFont;           // 「Aボタン / クリックで はじめる」(点滅)
	SpriteRender m_keyGuide;          // 下の操作案内(キーの絵 + 説明。SpriteGen/make_title_guide.py)

	// ---- 難易度えらび(かんたん / 難しい / 神業) ----
	//  「神業」は、「難しい」で10000点以上とるまで「？？？」でえらべない
	void UpdateDifficultySelect();    // 入力で難易度をえらぶ
	void ApplyDifficultyLook();       // えらんでいる方を目立たせる
	static constexpr int DIFFICULTY_NUM = 3;
	FontRender m_difficultyFonts[DIFFICULTY_NUM];   // 「かんたん」「難しい」「神業」
	FontRender m_godLockFont;         // 「神業」がえらべない時の、解放のしかた
	SpriteRender m_godLockIcon;       // 「神業」がえらべない時の、鍵のマーク(「？？？」の左)
	FontRender m_difficultyInfoFont;  // えらんでいる難易度の説明
	bool m_prevLeft = false;          // 前のフレームで左を押していたか(押した瞬間を調べる用)
	bool m_prevRight = false;

	// ---- 神の羽子板(「神業」をクリアすると出てくる。使う / 使わない を切りかえる) ----
	void UpdateOneShotToggle();       // 入力(W S / ↑ ↓ / 十字キー上下 / クリック)で切りかえる
	void ApplyOneShotLook();
	FontRender m_oneShotFont;         // 「神の羽子板(一撃・能力ぜんぶ)」(右に ON / OFF スイッチ)
	SpriteRender m_oneShotSwitchOn;   // ON / OFF スイッチ(設定画面と同じ画像。SpriteGen/make_switch.py)
	SpriteRender m_oneShotSwitchOff;
	bool m_shownOneShotOn = false;    // 今の表示が「使う」か(設定画面で切りかえた時に、表示を合わせる)
	bool m_isOneShotHover = false;    // マウスが乗っているか(乗っている時のクリックは、スタートではなく切りかえ)
	bool m_prevUp = false;
	bool m_prevDown = false;

	// ---- はじめる前の確認(「「難しい」で はじめますか？」 はい / いいえ) ----
	void OpenConfirm();               // 確認を出す
	void UpdateConfirm();             // はい / いいえ をえらぶ
	void ApplyConfirmLook();          // えらんでいる方を目立たせる
	void StartGame();                 // ロード画面へ進む
	bool m_isConfirm = false;         // 確認を出しているか
	int  m_confirmCursor = 0;         // 0 = はい、1 = いいえ
	SpriteRender m_confirmVeil;       // 後ろをうす暗くする
	SpriteRender m_confirmBack;       // 確認のわく(和紙っぽいクリーム色)
	FontRender m_confirmFont;         // 「「難しい」で はじめますか？」
	FontRender m_confirmInfoFont;     // 難易度の説明
	FontRender m_confirmYesFont;      // 「はい」
	FontRender m_confirmNoFont;       // 「いいえ」
	FontRender m_confirmGuideFont;    // 操作の案内

	// ---- やめるボタン(右下) ----
	void UpdateQuitHover();           // マウスが乗っているか調べる
	void ApplyQuitLook();             // 乗っている時は目立たせる
	void QuitGame();                  // ゲームを終わる
	FontRender m_quitFont;            // 「やめる」
	bool m_isQuitHover = false;       // マウスが乗っているか

	float m_timer = 0.0f;             // 案内の点滅用
};
