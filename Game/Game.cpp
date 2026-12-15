#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "GameCamera.h"
#include "MainMap.h"
#include "PowerUpEffect.h"
#include "Shopkeeper.h"
#include "Enemy.h"
#include "Result.h"
#include "TrajectoryLine.h"
#include "Input.h"
#include "UiSound.h"
#include "Loading.h"
#include "Title.h"
#include "GameSettings.h"
#include "SettingsMenu.h"

namespace
{
	// ---- ボスを倒した時の文字(筆文字。大きく出て小さくなり、最後にすっと消える) ----
	const wchar_t* BOSS_MESSAGE_TEXT = L"ボス撃破！";
	// 設定の歯車(タイトルと同じ絵。SpriteGen/make_title_guide.py で作る)。画面の左上の「難易度」の下に置く
	const char* SETTINGS_ICON_TEXTURE = "Assets/sprite/title_settings.DDS";
	const float SETTINGS_ICON_SIZE = 120.0f;
	const Vector3 SETTINGS_ICON_POS(-862.0f, 415.0f, 0.0f);   // 真ん中(上に難易度の文字が入る高さ)

	const float BOSS_MESSAGE_Y = 170.0f;          // 文字の真ん中の高さ(画面の真ん中が0)
	const float BOSS_MESSAGE_SCALE = 2.6f;
	const float BOSS_MESSAGE_SUB_Y = 60.0f;       // 「+3000点」の真ん中の高さ
	const float BOSS_MESSAGE_SUB_SCALE = 1.5f;
	const float BOSS_MESSAGE_POP_TIME = 0.18f;    // 大きい所から、元の大きさになるまで
	const float BOSS_MESSAGE_POP_SCALE = 2.2f;    // 出始めの大きさ(元の何倍か)
	const float BOSS_MESSAGE_FADE_TIME = 0.5f;    // 最後のこの時間で消える
	const Vector4 BOSS_MESSAGE_COLOR(1.0f, 0.82f, 0.28f, 1.0f);     // 金色
	const Vector4 BOSS_MESSAGE_SUB_COLOR(1.0f, 0.97f, 0.9f, 1.0f);  // 白
	const Vector4 BOSS_MESSAGE_EDGE_COLOR(0.07f, 0.06f, 0.06f, 1.0f); // 墨のふち
	const float BOSS_MESSAGE_EDGE_SIZE = 4.0f;
	// 筆文字の大きさ(大きさ1の時)。半角1文字 ≒ 22、全角1文字 ≒ 44、高さ ≒ 44
	const float BRUSH_HALF_HEIGHT = 22.0f;

	float EstimateBrushWidth(const wchar_t* text)
	{
		float width = 0.0f;
		for (const wchar_t* c = text; *c != L'\0'; c++)
		{
			width += (*c < 0x100) ? 22.0f : 44.0f;
		}
		return width;
	}

	// 文字の色に透明度を掛ける(文字の描画は色と透明度を掛け合わせた値を使うため)
	Vector4 PremultiplyColor(const Vector4& color, float alpha)
	{
		float a = color.w * alpha;
		return Vector4(color.x * a, color.y * a, color.z * a, a);
	}

	// 文字の真ん中を (0, y) にして、大きさと透明度を決める(拡大の中心も文字の真ん中)
	void SetCenterFont(FontRender& font, float halfWidth, float y, float scale, const Vector4& color, float alpha)
	{
		font.SetScale(scale);
		font.SetColor(PremultiplyColor(color, alpha));
		font.SetShadowParam(true, BOSS_MESSAGE_EDGE_SIZE, PremultiplyColor(BOSS_MESSAGE_EDGE_COLOR, alpha));
		//  (エンジンの中で y は「1 - y」にされ、単位はピクセルなので、こう渡す)
		font.SetPivot(halfWidth, 1.0f - BRUSH_HALF_HEIGHT);
		font.SetPosition(Vector3(0.0f, y, 0.0f));
	}
}


bool Game::Start()
{
	// 読み込みを1段ずつ進める。全部終わるまで false を返す(次のフレームでまた呼ばれる)
	//  ※ Start() が true を返すまでは、Update() も Render() も呼ばれない
	LoadStep();
	return IsLoaded();
}

int Game::GetEnemyPoolTotal() const
{
	int total = Enemy::NORMAL_TYPE_NUM * ENEMY_POOL_PER_TYPE;
	if (GameSettings::IsGod())
	{
		total += PURPLE_POOL_NUM;   // 紫の凧は「神業」の時だけ
	}
	return total;
}

float Game::GetLoadProgress() const
{
	if (IsLoaded())
	{
		return 1.0f;
	}
	// 凧を作る段は、作った数に合わせて進める
	float step = (float)m_loadStep;
	if (m_loadStep == enLoad_Enemies)
	{
		step += (float)m_createdEnemyNum / (float)GetEnemyPoolTotal();
	}
	return step / (float)enLoad_Done;
}

void Game::LoadStep()
{
	switch (m_loadStep)
	{
	case enLoad_Map:
		// 前のゲームの記録を消す
		Enemy::ResetDefeatedCount();
		Enemy::ResetAbilityFlag();
		GameSettings::SetPractice(false);

		// マップ(地形・屋台)。プレイヤーより先に作る(立つ地面の当たり判定を先に用意する)
		NewGO<MainMap>(0, "mainMap");
		break;

	case enLoad_Player:
		// マウスで視点を動かせるように、マウスを画面に閉じ込める
		GameInput::SetMouseLock(true);

		//プレイヤーのオブジェクトを作る。
		player = NewGO<Player>(0, "player");

		//ゲームカメラのオブジェクトを作る。
		gameCamera = NewGO<GameCamera>(0, "gamecamera");
		break;

	case enLoad_Objects:
		// ねらいは弾の予測線で見せる(十字のレティクルはなくした)
		// 弾の予測線を作る(カメラの後に更新するので優先度2)
		NewGO<TrajectoryLine>(2, "trajectoryLine");

		// 能力付与(連射・散弾・即着弾)の演出とゲージ
		NewGO<PowerUpEffect>(2, "powerUpEffect");

		// 屋台の店主(スタート前に話しかける。会話の箱などを上に重ねて描くので優先度3)
		NewGO<Shopkeeper>(3, "shopkeeper");
		break;

	case enLoad_Enemies:
	{
		// 凧をロード中にまとめて作っておく(ラグ対策: 出すたびに作ると重いため)
		//  1フレームで全部作ると止まってしまうので、ENEMIES_PER_FRAME 体ずつ作る
		const int normalTotal = Enemy::NORMAL_TYPE_NUM * ENEMY_POOL_PER_TYPE;
		const int total = GetEnemyPoolTotal();
		for (int n = 0; n < ENEMIES_PER_FRAME && m_createdEnemyNum < total; n++)
		{
			Enemy* enemy = NewGO<Enemy>(0, "enemy");
			if (m_createdEnemyNum < normalTotal)
			{
				enemy->SetEnemyType((Enemy::EnemyType)(m_createdEnemyNum / ENEMY_POOL_PER_TYPE));
			}
			else
			{
				enemy->SetEnemyType(Enemy::enPurple);
			}
			m_createdEnemyNum++;
		}
		if (m_createdEnemyNum < total)
		{
			return;   // まだ残っている(次のフレームで続き)
		}
		// 球が当たった所の穴のモデルも、ここで作っておく
		if (Enemy::CreateHolePool(ENEMIES_PER_FRAME * 2) == false)
		{
			return;
		}
		break;
	}

	case enLoad_Sky:
		// ボスも、ロード中に1体だけ作っておく(出番が来るまでは、しまっておく)
		m_boss = NewGO<Enemy>(0, "enemy");
		m_boss->SetEnemyType(Enemy::enBoss);
		m_isBossSpawned = false;
		m_wasBossDefeated = false;
		m_messageTimer = 0.0f;
		m_difficulty = 0.0f;
		Enemy::SetDifficulty(0.0f);

		SpawnFirstEnemies(ENEMY_NUM);

		//空の処理
		m_skyCube = NewGO<SkyCube>(0, "skycube");

		// 既存の昼空
		m_skyCube->SetType(enSkyCubeType_Day);

		m_skyCube->SetScale(2000.0f);
		m_skyCube->SetLuminance(1.0f);
		break;

	case enLoad_Hud:
		LoadHud();
		break;

	default:
		break;
	}
	m_loadStep++;
}

void Game::LoadHud()
{
	// 制限時間の表示
	//  「残り時間 3:00」。右下の「得点」と同じく、白い筆文字に黒いふち
	m_timerFont.SetFontType(enFontType_Brush);
	m_timerFont.SetText(L"残り時間 3:00");
	m_timerFont.SetPosition(Vector3(-175.0f, 500.0f, 0.0f));  // 画面の上の真ん中(文字の位置は左上はし)
	m_timerFont.SetScale(1.3f);
	m_timerFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
	m_timerFont.SetShadowParam(true, 3.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));

	// 今の難易度(左上。設定の歯車の上)
	UpdateDifficultyFont();

	// 設定の歯車(左上。難易度の下)
	m_settingsIcon.Init(SETTINGS_ICON_TEXTURE, SETTINGS_ICON_SIZE, SETTINGS_ICON_SIZE);
	m_settingsIcon.SetPivot(Vector2(0.5f, 0.5f));
	m_settingsIcon.SetPosition(SETTINGS_ICON_POS);
	m_settingsIcon.Update();

	// (操作説明は、左下の「移動」「射撃」アイコンで出す。Player が描く)

	// ボスを倒した時の文字(出す時に中身を入れる。筆文字に、墨のふち)
	m_messageFont.SetFontType(enFontType_Brush);
	m_messageSubFont.SetFontType(enFontType_Brush);
	m_bossHpFont.SetPosition(Vector3(-BOSS_HP_BAR_WIDTH * 0.5f, BOSS_HP_BAR_Y + 65.0f, 0.0f));   // バーの左上
	m_bossHpFont.SetFontType(enFontType_Brush);   // 和風の筆文字(残り時間・得点と同じ)
	m_bossHpFont.SetScale(0.9f);
	m_bossHpFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
	m_bossHpFont.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));

	// ボスのHPバー(白い画像を広げて、色を付ける)
	//  黒いふち → 後ろ(暗い色) → 緑のゲージ の順に重ねて描く
	const float frameW = BOSS_HP_BAR_WIDTH + BOSS_HP_BAR_EDGE * 2.0f;
	const float frameH = BOSS_HP_BAR_HEIGHT + BOSS_HP_BAR_EDGE * 2.0f;
	m_bossHpFrame.Init("Assets/sprite/white.DDS", frameW, frameH);
	m_bossHpFrame.SetPivot(Vector2(0.5f, 0.5f));
	m_bossHpFrame.SetPosition(Vector3(0.0f, BOSS_HP_BAR_Y, 0.0f));
	m_bossHpFrame.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_bossHpFrame.Update();

	m_bossHpBack.Init("Assets/sprite/white.DDS", BOSS_HP_BAR_WIDTH, BOSS_HP_BAR_HEIGHT);
	m_bossHpBack.SetPivot(Vector2(0.5f, 0.5f));
	m_bossHpBack.SetPosition(Vector3(0.0f, BOSS_HP_BAR_Y, 0.0f));
	m_bossHpBack.SetMulColor(Vector4(0.12f, 0.16f, 0.13f, 1.0f));
	m_bossHpBack.Update();

	// ゲージは左はしを基準にして、横の大きさで長さを変える
	m_bossHpGauge.Init("Assets/sprite/white.DDS", BOSS_HP_BAR_WIDTH, BOSS_HP_BAR_HEIGHT);
	m_bossHpGauge.SetPivot(Vector2(0.0f, 0.5f));
	m_bossHpGauge.SetPosition(Vector3(-BOSS_HP_BAR_WIDTH * 0.5f, BOSS_HP_BAR_Y, 0.0f));
	m_bossHpGauge.SetMulColor(Vector4(0.25f, 0.85f, 0.30f, 1.0f));
	m_bossHpGauge.Update();

	// レイトレーシングは使わない(重いため)
	g_renderingEngine->DisableRaytracing();
}

void Game::UpdateDifficultyFont()
{
	// 今の難易度(左上。設定の歯車の上)。「神業」は金色。神の羽子板を使っている時は、それも書く
	const wchar_t* name = L"かんたん";
	Vector4 color(1.0f, 1.0f, 1.0f, 1.0f);
	switch (GameSettings::GetDifficulty())
	{
	case GameSettings::enDifficultyHard:
		name = L"難しい";
		color = Vector4(1.0f, 0.55f, 0.45f, 1.0f);   // 朱色っぽく
		break;
	case GameSettings::enDifficultyGod:
		name = L"神業";
		color = Vector4(1.0f, 0.82f, 0.25f, 1.0f);   // 金色
		break;
	default:
		break;
	}
	wchar_t text[64];
	swprintf_s(text, L"難易度　%ls%ls", name, GameSettings::IsOneShotOn() ? L"　(神の羽子板)" : L"");
	m_difficultyFont.SetFontType(enFontType_Brush);
	m_difficultyFont.SetText(text);
	m_difficultyFont.SetPosition(Vector3(-920.0f, 520.0f, 0.0f));   // 文字の左上はし
	m_difficultyFont.SetScale(0.95f);
	m_difficultyFont.SetColor(color);
	m_difficultyFont.SetShadowParam(true, 3.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_shownOneShotOn = GameSettings::IsOneShotOn();
}

bool Game::CanOpenSettings() const
{
	if (GameSettings::IsMenuOpen() || m_isTimeUp)
	{
		return false;
	}
	// ロード中・カウントダウン中は開かない。ただし、店主と話す場面や試し打ち中は開ける
	//  (その間も Loading は残っている = カウントダウン待ちのため)
	const bool isLoading = (FindGO<Loading>("loading") != nullptr);
	return isLoading == false || Shopkeeper::CanOpenSettings();
}

void Game::Update()
{
	 // 設定画面で神の羽子板を切りかえたら、左上の表示も変える
	 if (m_shownOneShotOn != GameSettings::IsOneShotOn())
	 {
		 UpdateDifficultyFont();
	 }

	 // 空はカメラについていく
	 m_skyCube->SetPosition(g_camera3D->GetPosition());

	 // Esc(コントローラーは X か START)で設定画面を開く(店主と話す場面でも開けるよう、下の「止める」より先に調べる)
	 if (CanOpenSettings()
		 && (GameInput::IsEscTrigger() || GameInput::IsPadTrigger(enButtonX) || GameInput::IsPadTrigger(enButtonStart)))
	 {
		 SettingsMenu::Open();
		 return;
	 }

	 // 設定画面が開いている間と、スタート待ちの間は、ゲームを止める(時間も減らない)
	 if (GameSettings::IsGameStopped())
	 {
		 return;
	 }

	 // 試し打ち中は、凧の補充だけする(時間は減らさない。難易度もボスもそのまま)
	 if (GameSettings::IsPractice())
	 {
		 UpdateSpawn();
		 return;
	 }

	 // 制限時間を減らす
	 //  ・ロード画面〜カウントダウンの間は、上の IsGameStopped() で止まるので減らない
	 //  ・ウィンドウを動かした時などに1フレームが長くなっても、0.1秒までしか減らさない
	 if (m_isTimeUp == false)
	 {
		 float deltaTime = g_gameTime->GetFrameDeltaTime();
		 if (deltaTime > 0.1f)
		 {
			 deltaTime = 0.1f;
		 }
		 m_timeLimit -= deltaTime;

		 if (m_timeLimit <= 0.0f)
		 {
			 m_timeLimit = 0.0f;
			 m_isTimeUp = true;     // ← 0になったらフラグを立てる
			 UiSound::Play(UiSound::enBell);   // 「スタート！」と同じ鈴で、おしまいの合図
		 }
	 }

	 // 「3:00」の形で表示(切り上げると、最初が3:00に見える)
	 int total = (int)ceilf(m_timeLimit);
	 wchar_t text[32];
	 swprintf_s(text, L"残り時間 %d:%02d", total / 60, total % 60);
	 m_timerFont.SetText(text);

	 if (m_isTimeUp)
	 {
		 EndGame();
		 return;
	 }

	 // 時間がたつほど難易度を上げる。最後にボスを出す
	 UpdateDifficulty();
	 UpdateBoss(1.0f / 60.0f);

	 UpdateSpawn();
}

void Game::UpdateSpawn()
{
	 // 飛んでいる凧が決めた数より少なければ、崖下から補充する
	 // (倒した分も、逃げられた分も補充される。ボスは数えない)
	 m_spawnTimer -= 1.0f / 60.0f;
	 if (m_spawnTimer <= 0.0f)
	 {
		 int aliveNum = 0;
		 for (Enemy* enemy : Enemy::GetList())
		 {
			 // ボスと護衛と紫の凧(じゃまをする、おまけの凧)は数えない
			 if (enemy->IsAlive() && enemy->IsBoss() == false && enemy->IsGuard() == false
				 && enemy->IsPurple() == false) { aliveNum++; }
		 }
		 if (aliveNum < GetTargetEnemyNum())
		 {
			 SpawnEnemy();
			 m_spawnTimer = GetSpawnInterval();
		 }
	 }
}

void Game::UpdateDifficulty()
{
	// 始まってからの時間。ボスが出る時に難易度が 1.0 になるようにする
	//  例) 3分・残り1:00でボス → 0秒で0.0、60秒で0.5、120秒で1.0
	float elapsed = TIME_LIMIT - m_timeLimit;
	float level = elapsed / (TIME_LIMIT - BOSS_APPEAR_TIME);
	if (level < 0.0f) { level = 0.0f; }
	if (level > 1.0f) { level = 1.0f; }

	m_difficulty = level;
	Enemy::SetDifficulty(level);   // 次に出てくる凧から、速さなどが変わる
}

int Game::GetTargetEnemyNum() const
{
	// 試し打ちの間は、決まった数だけ
	if (GameSettings::IsPractice())
	{
		return PRACTICE_ENEMY_NUM;
	}
	const bool isGod = GameSettings::IsGod();
	// ボスと戦っている間は、ふつうの凧を少なめにする
	if (m_isBossSpawned && m_boss != nullptr && m_boss->IsAlive())
	{
		return isGod ? GOD_ENEMY_NUM_BOSS : ENEMY_NUM_BOSS;
	}
	// 「神業」は、最初から凧が多い
	const float minNum = (float)(isGod ? GOD_ENEMY_NUM_MIN : ENEMY_NUM_MIN);
	const float maxNum = (float)(isGod ? GOD_ENEMY_NUM_MAX : ENEMY_NUM_MAX);
	float num = minNum + (maxNum - minNum) * m_difficulty;
	return (int)(num + 0.5f);   // 四捨五入
}

float Game::GetSpawnInterval() const
{
	// 「神業」は、補充もずっと速い
	if (GameSettings::IsGod())
	{
		return GOD_SPAWN_INTERVAL_MIN + (GOD_SPAWN_INTERVAL_MAX - GOD_SPAWN_INTERVAL_MIN) * m_difficulty;
	}
	return SPAWN_INTERVAL_MIN + (SPAWN_INTERVAL_MAX - SPAWN_INTERVAL_MIN) * m_difficulty;
}

void Game::UpdateBoss(float deltaTime)
{
	// 残り時間が BOSS_APPEAR_TIME 秒になったら、ボスを出す
	if (m_isBossSpawned == false && m_timeLimit <= BOSS_APPEAR_TIME)
	{
		SpawnBoss();
	}

	// ボスを倒した瞬間
	if (m_isBossSpawned && m_wasBossDefeated == false && Enemy::IsBossDefeated())
	{
		m_wasBossDefeated = true;
		m_messageFont.SetText(BOSS_MESSAGE_TEXT);
		wchar_t text[64];
		swprintf_s(text, L"+%d点", Enemy::GetPoint(Enemy::enBoss));
		m_messageSubFont.SetText(text);
		m_messageSubHalfWidth = EstimateBrushWidth(text) * 0.5f;
		m_messageTimer = MESSAGE_TIME;
	}

	if (m_messageTimer > 0.0f)
	{
		m_messageTimer -= deltaTime;
		UpdateBossMessage();
	}

	UpdateBossGuards(deltaTime);

	// ボスのHPバー(黒いふちの、緑のゲージ)
	if (m_boss != nullptr && m_boss->IsAlive())
	{
		int hp = m_boss->GetHp();
		int maxHp = m_boss->GetMaxHp();
		float rate = (maxHp > 0) ? (float)hp / (float)maxHp : 0.0f;

		// ゲージは、本当のHPに少しずつ近づける(すっと減って見える)
		m_bossHpRate += (rate - m_bossHpRate) * 0.2f;
		if (fabsf(rate - m_bossHpRate) < 0.001f)
		{
			m_bossHpRate = rate;
		}
		m_bossHpGauge.SetScale(Vector3(m_bossHpRate, 1.0f, 1.0f));
		m_bossHpGauge.Update();

		wchar_t text[64];
		swprintf_s(text, L"BOSS  %d/%d", hp, maxHp);
		m_bossHpFont.SetText(text);
	}
}

void Game::SpawnBoss()
{
	m_isBossSpawned = true;
	if (m_boss == nullptr)
	{
		return;
	}

	// 谷の真ん中あたりから、大きく上がってくる
	//  ※ x の値は SpawnEnemy の minX 〜 maxX の間にする
	Vector3 pos(-2000.0f, -1500.0f, 0.0f);
	const float targetY = 350.0f;   // 少し見上げる高さ
	m_boss->Activate(pos, targetY, player->GetPosition());

	// ボスといっしょに、護衛のタンクをボスの前にならべる
	for (int i = 0; i < BOSS_GUARD_NUM; i++)
	{
		SpawnBossGuard(i);
	}
	m_guardTimer = BOSS_GUARD_INTERVAL;
}

void Game::SpawnBossGuard(int slot)
{
	// 使っていないタンクを探す(全部出ていたら、今回は出さない)
	Enemy* guard = nullptr;
	for (Enemy* e : Enemy::GetList())
	{
		if (e->IsActive() == false && e->GetEnemyType() == Enemy::enTank)
		{
			guard = e;
			break;
		}
	}
	if (guard == nullptr)
	{
		return;
	}

	// ボスの、ふだんの位置(左右に動く真ん中)。SpawnBoss の位置と合わせる
	const Vector3 bossPos(-2000.0f, 0.0f, 0.0f);

	// ボスからプレイヤーへの向き(水平)と、その横の向き
	Vector3 toPlayer = player->GetPosition() - bossPos;
	toPlayer.y = 0.0f;
	if (toPlayer.Length() < 1.0f)
	{
		toPlayer = Vector3(1.0f, 0.0f, 0.0f);
	}
	toPlayer.Normalize();
	Vector3 side(-toPlayer.z, 0.0f, toPlayer.x);

	// ボスの少し前に、横にならべる(真ん中が slot = 中央)。少しだけばらつかせる
	std::uniform_real_distribution<float> jitter(-80.0f, 80.0f);
	float sideOffset = ((float)slot - (float)(BOSS_GUARD_NUM - 1) * 0.5f) * BOSS_GUARD_SPACING + jitter(m_rand);
	Vector3 pos = bossPos + toPlayer * (BOSS_GUARD_DISTANCE + jitter(m_rand)) + side * sideOffset;
	if (pos.x > -800.0f)
	{
		pos.x = -800.0f;   // 崖の上には出さない(谷の中にとどめる)
	}
	pos.y = -900.0f;   // ボスと同じくらいに上がってくるよう、浅い所から出す

	// プレイヤーとボスを結ぶ線のあたり(ボスの体の下半分をかくす高さ)
	std::uniform_real_distribution<float> heightDist(250.0f, 330.0f);
	guard->Activate(pos, heightDist(m_rand), player->GetPosition());
	guard->SetGuard(true);
}

int Game::CountBossGuards() const
{
	int num = 0;
	for (Enemy* e : Enemy::GetList())
	{
		if (e->IsAlive() && e->IsGuard())
		{
			num++;
		}
	}
	return num;
}

void Game::UpdateBossGuards(float deltaTime)
{
	if (m_isBossSpawned == false || m_boss == nullptr)
	{
		return;
	}

	// ボスを倒したら、護衛は上に逃げていく
	if (m_boss->IsAlive() == false)
	{
		for (Enemy* e : Enemy::GetList())
		{
			if (e->IsGuard())
			{
				e->StopGuard();
			}
		}
		return;
	}

	// 護衛が倒されて減っていたら、少しずつ補充する
	m_guardTimer -= deltaTime;
	if (m_guardTimer <= 0.0f)
	{
		m_guardTimer = BOSS_GUARD_INTERVAL;
		if (CountBossGuards() < BOSS_GUARD_NUM)
		{
			std::uniform_int_distribution<int> slotDist(0, BOSS_GUARD_NUM - 1);
			SpawnBossGuard(slotDist(m_rand));
		}
	}
}


void Game::SpawnFirstEnemies(int num)
{
	// 最初は高さをばらけさせて、すぐ何体か見えるようにする
	std::uniform_real_distribution<float> startY(-2200.0f, -700.0f);
	for (int i = 0; i < num; i++)
	{
		SpawnEnemy(startY(m_rand));
	}
}

void Game::ResetEnemies(int num)
{
	// 出ている凧(落ちている途中のものも)を全部しまって、ゲームが始まった時と同じように出しなおす
	for (Enemy* enemy : Enemy::GetList())
	{
		enemy->Deactivate();
	}
	m_spawnTimer = SPAWN_INTERVAL_MIN;
	SpawnFirstEnemies(num);
}

void Game::SpawnEnemy(float startY)
{
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);

	// 種類の出やすさ(数字が大きいほど出やすい)
	//  能力付与がいつも一番出やすい。難易度が上がるほど、スピードとタンクが増える
	//                     ノーマル スピード タンク 能力付与
	const float easy[] = { 30.0f,   15.0f,   10.0f, 45.0f };   // 難易度 0.0
	const float hard[] = { 20.0f,   25.0f,   20.0f, 35.0f };   // 難易度 1.0
	float weights[Enemy::NORMAL_TYPE_NUM];
	for (int i = 0; i < Enemy::NORMAL_TYPE_NUM; i++)
	{
		weights[i] = easy[i] + (hard[i] - easy[i]) * m_difficulty;
	}

	// 能力付与(金の凧)は、飛んでいるのが SPECIAL_MAX_NUM 体までにする(多すぎると能力がもらい放題になる)
	//  (撃たれて落ちている凧は数えない)
	int specialNum = 0;
	for (Enemy* e : Enemy::GetList())
	{
		if (e->IsAlive() && e->GetEnemyType() == Enemy::enSpecial)
		{
			specialNum++;
		}
	}
	const bool canSpawnSpecial = (specialNum < SPECIAL_MAX_NUM);
	if (canSpawnSpecial == false)
	{
		weights[Enemy::enSpecial] = 0.0f;
	}
	std::discrete_distribution<int> typeDist(weights, weights + Enemy::NORMAL_TYPE_NUM);
	Enemy::EnemyType type = (Enemy::EnemyType)typeDist(m_rand);

	// 「神業」では、ときどき紫の凧(当てると減点、逃げきると得点)を出す。試し打ちの間は出さない
	if (GameSettings::IsGod() && GameSettings::IsPractice() == false)
	{
		int purpleNum = 0;
		for (Enemy* e : Enemy::GetList())
		{
			if (e->IsAlive() && e->IsPurple())
			{
				purpleNum++;
			}
		}
		const float purpleRate = PURPLE_RATE_MIN + (PURPLE_RATE_MAX - PURPLE_RATE_MIN) * m_difficulty;
		if (purpleNum < PURPLE_MAX_NUM && unit(m_rand) < purpleRate)
		{
			type = Enemy::enPurple;
		}
	}

	// 崖のふちは x = -250。それより谷側(-X)の範囲から出す
	//  ※数値は Game/MapGen/gen_stage.py の EDGE_X などと合わせる
	const float minX = -3200.0f;
	const float maxX = -700.0f;
	const float halfZ = 1800.0f;

	Vector3 pos;
	pos.x = minX + unit(m_rand) * (maxX - minX);
	pos.z = (unit(m_rand) * 2.0f - 1.0f) * halfZ;
	pos.y = startY;

	// 上がってくる高さ
	//  プレイヤーの目の高さは y=80 くらい。凧の黄色い部分の中心は 凧の位置+65(×大きさ) なので、
	//  0〜300 にすると「目線くらい 〜 少し見上げる」高さになる
	const float minTargetY = 0.0f;
	const float maxTargetY = 300.0f;
	float targetY = minTargetY + unit(m_rand) * (maxTargetY - minTargetY);

	// 使っていない凧を探す(決めた種類が全部出ていたら、別の種類)
	Enemy* enemy = nullptr;
	for (Enemy* e : Enemy::GetList())
	{
		if (e->IsActive() == false && e->GetEnemyType() == type)
		{
			enemy = e;
			break;
		}
	}
	if (enemy == nullptr)
	{
		for (Enemy* e : Enemy::GetList())
		{
			// ボスと紫の凧はここでは出さない。金の凧が上限まで出ている時は、金の凧も出さない
			if (e->IsActive() == false && e->IsBoss() == false && e->IsPurple() == false
				&& (canSpawnSpecial || e->GetEnemyType() != Enemy::enSpecial))
			{
				enemy = e;
				break;
			}
		}
	}
	if (enemy == nullptr)
	{
		return;   // 全部出ている(次の補充の時にまた探す)
	}
	enemy->Activate(pos, targetY, player->GetPosition());
}

void Game::UpdateBossMessage()
{
	const float elapsed = MESSAGE_TIME - m_messageTimer;   // 出てからの時間

	// 大きい所からドン!と小さくなる(「+3000点」は少しおくれて出る)
	float p = fminf(elapsed / BOSS_MESSAGE_POP_TIME, 1.0f);
	float ease = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);
	float rate = BOSS_MESSAGE_POP_SCALE + (1.0f - BOSS_MESSAGE_POP_SCALE) * ease;
	float subP = fmaxf(0.0f, fminf((elapsed - 0.25f) / BOSS_MESSAGE_POP_TIME, 1.0f));

	// 最後にすっと消える
	float alpha = fminf(p * 2.0f, 1.0f);
	if (m_messageTimer < BOSS_MESSAGE_FADE_TIME)
	{
		alpha = fmaxf(0.0f, m_messageTimer / BOSS_MESSAGE_FADE_TIME);
	}

	SetCenterFont(m_messageFont, EstimateBrushWidth(BOSS_MESSAGE_TEXT) * 0.5f, BOSS_MESSAGE_Y,
		BOSS_MESSAGE_SCALE * rate, BOSS_MESSAGE_COLOR, alpha);
	SetCenterFont(m_messageSubFont, m_messageSubHalfWidth, BOSS_MESSAGE_SUB_Y,
		BOSS_MESSAGE_SUB_SCALE * (1.3f - 0.3f * subP), BOSS_MESSAGE_SUB_COLOR, alpha * subP);
}

void Game::Render(RenderContext& rc)
{
	// 店主に話しかけるまでは、残り時間は出さない
	if (Shopkeeper::IsWaitingFirstTalk() == false)
	{
		m_timerFont.Draw(rc);
	}
	m_difficultyFont.Draw(rc);
	m_settingsIcon.Draw(rc);

	if (m_boss != nullptr && m_boss->IsAlive())
	{
		m_bossHpFrame.Draw(rc);
		m_bossHpBack.Draw(rc);
		m_bossHpGauge.Draw(rc);
		m_bossHpFont.Draw(rc);
	}
	if (m_messageTimer > 0.0f)
	{
		m_messageFont.Draw(rc);
		m_messageSubFont.Draw(rc);
	}
}



void Game::EndGame()
{
	// マウスを自由に戻す
	GameInput::SetMouseLock(false);

	// リザルトを出す(ポイントと撃破数は、リザルトが Enemy から読む)
	NewGO<Result>(0, "result");

	DeleteInGameObjects();
}

void Game::ReturnToTitle()
{
	// マウスを自由に戻す
	GameInput::SetMouseLock(false);

	// ロード画面を出してから、タイトルへ(タイトルの背景の読み込みで止まるため)
	NewGO<TitleLoading>(10, TitleLoading::NAME);

	DeleteInGameObjects();
}

void Game::DeleteInGameObjects()
{
	// インゲームのオブジェクトを片づける
	DeleteGO(player);
	DeleteGO(gameCamera);
	DeleteGO(m_skyCube);

	MainMap* mainMap = FindGO<MainMap>("mainMap");
	if (mainMap != nullptr) { DeleteGO(mainMap); }

	TrajectoryLine* trajectoryLine = FindGO<TrajectoryLine>("trajectoryLine");
	if (trajectoryLine != nullptr) { DeleteGO(trajectoryLine); }

	PowerUpEffect* powerUpEffect = FindGO<PowerUpEffect>("powerUpEffect");
	if (powerUpEffect != nullptr) { DeleteGO(powerUpEffect); }

	Shopkeeper* shopkeeper = FindGO<Shopkeeper>("shopkeeper");
	if (shopkeeper != nullptr) { DeleteGO(shopkeeper); }

	// ロード画面(試し打ち中に設定画面から「タイトルへ戻る」をえらんだ時は、まだ残っている)
	Loading* loading = FindGO<Loading>("loading");
	if (loading != nullptr) { DeleteGO(loading); }

	// 敵は、リストをコピーして消す(消す時にリストが変わるため)
	std::vector<Enemy*> enemies = Enemy::GetList();
	for (Enemy* enemy : enemies)
	{
		DeleteGO(enemy);
	}

	DeleteGO(this);   // 自分(インゲーム)も消す
}

