#pragma once

#include <random>
#include "Bgm.h"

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
	static constexpr int LOAD_STEP_NUM = 5;
	int  m_loadStep = 0;              // 読み込みの段(0:音と設定・タイトルの曲 1:ゲームの曲 2:マップ 3:空と凧 4:文字)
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
	SpriteRender m_keyGuide;          // 下の操作案内(キーの絵 + 説明。SpriteGen/make_title_guide.py)

	// ---- カーソル(上下左右で、えらぶ所を動かす) ----
	//  設定(左上) ─ 難易度 ─ 神の羽子板(解放した後だけ) ─ ギャラリー(左下)・やめる(右下)
	enum EnFocus
	{
		enFocusNone = -1,             // (マウスがどこにも乗っていない)
		enFocusSettings,
		enFocusDifficulty,
		enFocusOneShot,
		enFocusGallery,
		enFocusQuit,
	};
	void UpdateFocus();               // 上下左右・マウスで、カーソルと難易度を動かす
	void SetFocus(EnFocus focus);     // カーソルを動かして、見た目を合わせる
	EnFocus FindMouseFocus() const;   // マウスが乗っている所
	void DecideFocus(EnFocus focus);  // その所を決定する
	void OpenSettings();
	void LockDirection();             // 今たおしている向きは、はなすまで反応させない(画面を切りかえる時)
	EnFocus m_focus = enFocusDifficulty;
	EnFocus m_mouseFocus = enFocusNone;   // 前のフレームで、マウスが乗っていた所

	// ---- 難易度えらび(かんたん / 難しい / 神業) ----
	//  「神業」は、「難しい」で10000点以上とるまで「？？？」でえらべない
	void UpdateDifficultySelect(bool left, bool right);   // 入力で難易度をえらぶ(left・right = 押した瞬間か)
	void ApplyDifficultyLook();       // えらんでいる方を目立たせる
	static constexpr int DIFFICULTY_NUM = 3;
	FontRender m_difficultyFonts[DIFFICULTY_NUM];   // 「かんたん」「難しい」「神業」
	FontRender m_godLockFont;         // 「神業」がえらべない時の、解放のしかた
	SpriteRender m_godLockIcon;       // 「神業」がえらべない時の、鍵のマーク(「？？？」の左)
	FontRender m_difficultyInfoFont;  // えらんでいる難易度の説明
	bool m_prevLeft = false;          // 前のフレームで左を押していたか(押した瞬間を調べる用)
	bool m_prevRight = false;

	// ---- 神の羽子板(「神業」をクリアすると出てくる。使う / 使わない を切りかえる) ----
	void ToggleOneShot();             // 切りかえる(カーソルを合わせて決定、またはクリック)
	void ApplyOneShotLook();
	void UpdateOneShotGlow();         // 文字のふちを、金色にゆっくり光らせる
	FontRender m_oneShotFont;         // 「神の羽子板(一撃・能力ぜんぶ)」(右に ON / OFF スイッチ)
	SpriteRender m_oneShotSwitchOn;   // ON / OFF スイッチ(設定画面と同じ画像。SpriteGen/make_switch.py)
	SpriteRender m_oneShotSwitchOff;
	bool m_shownOneShotOn = false;    // 今の表示が「使う」か(設定画面で切りかえた時に、表示を合わせる)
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
	SpriteRender m_confirmGuide;      // 操作の案内(キーの絵 + 説明)

	// ---- 設定ボタン(左上の歯車) ----
	void ApplySettingsLook();         // カーソルが合っている時は、少し大きく(輪郭の赤い絵にかえるのは Render)
	SpriteRender m_settingsButtonOn;  // カーソルが合っている時(歯車の輪郭が赤い)
	SpriteRender m_settingsButton;    // 灰色の歯車 + 下に「ESC / X」

	// ---- やめるボタン(右下) ----
	void ApplyQuitLook();             // カーソルが合っている時は目立たせる
	void QuitGame();                  // ゲームを終わる
	FontRender m_quitFont;            // 「やめる」

	// ---- ギャラリー(左下のボタン、またはコントローラーの Yボタンで開く) ----
	//  BGM が Audiostock(オーディオストック)の曲、メニューの効果音が 効果音ラボ の音であることを出す(見るだけ。再生はできない)
	void ApplyGalleryButtonLook();
	void OpenGallery();
	void CloseGallery();              // 閉じる
	void UpdateGallery();             // もどる
	void ApplyGalleryBackLook();      // 「もどる」の見た目(マウスが乗っている時は目立たせる)
	static constexpr int GALLERY_TRACK_NUM = Bgm::enBgmNum;
	FontRender m_galleryButtonFont;   // 「ギャラリー」(左下)
	bool m_isGallery = false;         // ギャラリーを出しているか
	bool m_isGalleryBackHover = false;   // 「もどる」に、マウスが乗っているか
	SpriteRender m_galleryBack;       // わく(和紙っぽいクリーム色。後ろのうす暗くするのは m_confirmVeil を使う)
	FontRender m_galleryTitleFont;    // 「ギャラリー」
	FontRender m_galleryTrackFonts[GALLERY_TRACK_NUM];   // 曲の名前
	FontRender m_galleryInfoFonts[GALLERY_TRACK_NUM];    // 「作品番号 ○○」(曲の名前の右)
	FontRender m_galleryCreditFont;   // 「BGM：Audiostock(オーディオストック)」
	FontRender m_gallerySeCreditFont; // 「メニューの効果音：効果音ラボ」
	FontRender m_galleryBackFont;     // 「もどる」
	SpriteRender m_galleryGuide;      // 操作の案内(キーの絵 + 「戻る」)

	float m_timer = 0.0f;             // 背景の凧とカメラのゆれ用
};
