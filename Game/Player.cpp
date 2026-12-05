#include "stdafx.h"
#include "Player.h"
#include "Ball.h"
#include "Enemy.h"
#include "Input.h"
#include "GameSettings.h"

namespace
{
	const float MOVE_SPEED = 300.0f;   // 歩く速さ(ダッシュ中は2倍)

	// 羽子板のスイングの角度(度)。向きが逆に見えたら符号を反対にする
	const float SWING_PITCH_DEG = 55.0f;   // 上側を前に倒す角度
	const float SWING_YAW_DEG = -25.0f;    // 面を真ん中のほうへ向ける角度
	// 振り切るまでの割合(残りの時間でゆっくり構えに戻る)
	const float SWING_HIT_RATE = 0.3f;

	// ゲームをする所(崖のふちの前。谷(-X)を向く)
	//  (屋台のカウンターの中 (690, 5, 852.5) だと不自然なので、前と同じ崖の前にした)
	const Vector3 PLAY_POS(-130.0f, 5.0f, 0.0f);
	// スタート前に立っている所(店の外。カウンターの前。店主に話しかけやすいように)
	//  ※屋台の位置は Game/MapGen/gen_stage.py の YATAI_CENTER_X / YATAI_CENTER_Z
	const Vector3 INTRO_START_POS(690.0f, 5.0f, 520.0f);

	// ---- 画面右下の HUD(画面の真ん中が 0,0。右と上がプラス) ----
	//  アイコンの絵は Game/SpriteGen/make_hud_icons.ps1 で作る
	// ポイント「得点 〇」(白い文字に黒いふち)と、倒した時の「+150」
	//  得点は画面の右上(文字の位置は左上はし)。「+150」は得点の数字の下に出す
	const Vector3 SCORE_POS(560.0f, 505.0f, 0.0f);
	const float   SCORE_SCALE = 1.6f;
	const Vector3 SCORE_POPUP_POS(740.0f, 400.0f, 0.0f);
	// 撃破数: 黄色い丸(凧が墜落する絵) + 数
	const char*   DEFEAT_ICON_TEXTURE = "Assets/sprite/icon_defeat.DDS";
	const Vector3 DEFEAT_ICON_POS(690.0f, -450.0f, 0.0f);    // 丸のまん中
	const float   DEFEAT_ICON_SIZE = 110.0f;
	const float   DEFEAT_COUNT_X = 755.0f;                   // 数の左はし
	const float   DEFEAT_COUNT_SCALE = 1.5f;
	const float   DEFEAT_POP_TIME = 0.3f;                    // 倒した時に丸がポンと大きくなる時間(秒)
	const float   DEFEAT_POP_SCALE = 0.3f;                   // その時、何割大きくなるか
	const Vector4 HUD_ORANGE(1.0f, 0.5f, 0.15f, 1.0f);              // 撃墜数の色(アイコンのオレンジと合わせる)
	const Vector4 HUD_BLACK(0.0f, 0.0f, 0.0f, 1.0f);
	// 覗く(ADS)のヒント: のぞき目のマーク + 「覗く」「右クリック」(文字は絵に入っている)
	const char*   ADS_ICON_TEXTURE = "Assets/sprite/icon_ads.DDS";
	const Vector3 ADS_ICON_POS(800.0f, -180.0f, 0.0f);
	const float   ADS_ICON_WIDTH = 115.0f;                   // 絵は 320x336 なので、縦は 1.05 倍
	const float   ADS_ICON_HEIGHT = 121.0f;
	const float   ADS_ICON_ALPHA = 0.85f;                    // ふだんは少しすけさせる
	// ---- 画面左下: 移動と射撃のヒント(絵の大きさは覗くのヒントと同じ) ----
	// 移動: 走る人の絵 + 「移動」「WASD・左スティック」
	const char*   MOVE_ICON_TEXTURE = "Assets/sprite/icon_move_hud.DDS";
	const Vector3 MOVE_ICON_POS(-875.0f, -465.0f, 0.0f);
	// 射撃: 羽根の絵 + 「射撃」「左クリック・R2」(移動の右)
	const char*   SHOT_ICON_TEXTURE = "Assets/sprite/icon_shot.DDS";
	const Vector3 SHOT_ICON_POS(-750.0f, -465.0f, 0.0f);
}

void Player::WarpToPlayPosition()
{
	position = PLAY_POS;
	moveSpeed = Vector3::Zero;
	characterController.SetPosition(position);
	m_modelRender.SetPosition(position);
}

float Player::GetSwingRate() const
{
	if (m_swingTimer >= SWING_TIME)
	{
		return 0.0f;
	}
	float t = m_swingTimer / SWING_TIME;   // 0.0〜1.0
	if (t < SWING_HIT_RATE)
	{
		// すばやく振る(最後は勢いを落とす)
		float a = t / SWING_HIT_RATE;
		return 1.0f - (1.0f - a) * (1.0f - a);
	}
	// ゆっくり戻す
	float b = (t - SWING_HIT_RATE) / (1.0f - SWING_HIT_RATE);
	return 1.0f - b * b * (3.0f - 2.0f * b);
}

void Player::UpdateScore()
{
	const float deltaTime = 1.0f / 60.0f;

	// ポイントが増えたら「+150」を出す(同時に倒したら合計)
	int score = Enemy::GetScore();
	if (score > m_lastScore)
	{
		wchar_t popup[32];
		swprintf_s(popup, L"+%d", score - m_lastScore);
		m_scorePopupFont.SetText(popup);
		m_scorePopupTimer = SCORE_POPUP_TIME;
	}
	m_lastScore = score;

	// 「+150」は少し上にのぼりながら消えていく
	if (m_scorePopupTimer > 0.0f)
	{
		m_scorePopupTimer -= deltaTime;
		if (m_scorePopupTimer < 0.0f) { m_scorePopupTimer = 0.0f; }
		float rate = m_scorePopupTimer / SCORE_POPUP_TIME;   // 1.0 → 0.0
		float alpha = fminf(1.0f, rate * 2.0f);              // 後半で消える
		m_scorePopupFont.SetPosition(Vector3(SCORE_POPUP_POS.x, SCORE_POPUP_POS.y + (1.0f - rate) * 30.0f, 0.0f));
		// 文字は色に透明度を掛けておく
		m_scorePopupFont.SetColor(Vector4(1.0f * alpha, 0.85f * alpha, 0.3f * alpha, alpha));
	}

	wchar_t text[64];
	swprintf_s(text, L"得点 %d", score);
	m_scoreFont.SetText(text);
	// 撃破数(黄色い丸の右に、数だけ)
	int defeated = Enemy::GetDefeatedCount();
	swprintf_s(text, L"%d", defeated);
	m_defeatedCountFont.SetText(text);

	// 倒したら、丸をポンと大きくしてから戻す
	if (defeated > m_lastDefeated)
	{
		m_defeatPopTimer = DEFEAT_POP_TIME;
	}
	m_lastDefeated = defeated;
	float pop = 0.0f;
	if (m_defeatPopTimer > 0.0f)
	{
		m_defeatPopTimer -= deltaTime;
		if (m_defeatPopTimer < 0.0f) { m_defeatPopTimer = 0.0f; }
		float t = m_defeatPopTimer / DEFEAT_POP_TIME;   // 1.0 → 0.0
		pop = DEFEAT_POP_SCALE * t * t;
	}
	m_defeatIcon.SetScale(Vector3(1.0f + pop, 1.0f + pop, 1.0f));
	m_defeatIcon.Update();

	// 覗いている間は、覗くのマークを金色に光らせる(ふだんは少しすけた白)
	float a = m_adsRate;
	m_adsIcon.SetMulColor(Vector4(
		1.0f,
		1.0f + (0.9f - 1.0f) * a,
		1.0f + (0.5f - 1.0f) * a,
		ADS_ICON_ALPHA + (1.0f - ADS_ICON_ALPHA) * a));
	m_adsIcon.Update();

	// 撃った瞬間は、射撃のマークを金色に光らせて少し大きくする(振り終わるまでに元に戻る)
	float s = 0.0f;
	if (m_swingTimer < SWING_TIME)
	{
		float t = 1.0f - m_swingTimer / SWING_TIME;   // 1.0 → 0.0
		s = t * t;
	}
	m_shotIcon.SetMulColor(Vector4(
		1.0f,
		1.0f + (0.9f - 1.0f) * s,
		1.0f + (0.5f - 1.0f) * s,
		ADS_ICON_ALPHA + (1.0f - ADS_ICON_ALPHA) * s));
	m_shotIcon.SetScale(Vector3(1.0f + 0.15f * s, 1.0f + 0.15f * s, 1.0f));
	m_shotIcon.Update();
}



Player::Player()
{
	m_modelRender.Init("Assets/hane_model/iata.tkm");

	// スタート前は店の外(カウンターの前)にいる。店主と話したら、崖の前へ移動する(WarpToPlayPosition)
	position = INTRO_START_POS;
	moveSpeed = Vector3::Zero;
	checkpointPos = PLAY_POS;   // 落ちた時は崖の前に戻す

	characterController.Init(25.0f, 75.0f, position);

	// モデルの初期位置を設定
	m_modelRender.SetPosition(position);


	// 効果音(0番:発射音、10番:命中音)は Title::Start で最初の1回だけ登録している

	// 画面右下: ポイント、その下に撃破数(黄色い丸のアイコン + 数)
	m_scoreFont.SetPosition(SCORE_POS);
	m_scoreFont.SetScale(SCORE_SCALE);
	m_scoreFont.SetFontType(enFontType_Brush);                  // 筆文字
	m_scoreFont.SetText(L"得点 0");
	m_scoreFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));     // 白い文字に、黒いふち
	m_scoreFont.SetShadowParam(true, 3.0f, HUD_BLACK);

	m_defeatIcon.Init(DEFEAT_ICON_TEXTURE, DEFEAT_ICON_SIZE, DEFEAT_ICON_SIZE);
	m_defeatIcon.SetPivot(Vector2(0.5f, 0.5f));
	m_defeatIcon.SetPosition(DEFEAT_ICON_POS);
	m_defeatIcon.Update();
	// 数は丸の右に、丸の高さのまん中にそろえる(文字の位置は左上。文字の高さ ≒ 44 × 大きさ)
	m_defeatedCountFont.SetPosition(Vector3(DEFEAT_COUNT_X, DEFEAT_ICON_POS.y + 22.0f * DEFEAT_COUNT_SCALE, 0.0f));
	m_defeatedCountFont.SetScale(DEFEAT_COUNT_SCALE);
	m_defeatedCountFont.SetColor(HUD_ORANGE);
	m_defeatedCountFont.SetShadowParam(true, 3.0f, HUD_BLACK);
	m_defeatedCountFont.SetText(L"0");

	// 覗く(ADS)のヒント
	m_adsIcon.Init(ADS_ICON_TEXTURE, ADS_ICON_WIDTH, ADS_ICON_HEIGHT);
	m_adsIcon.SetPivot(Vector2(0.5f, 0.5f));
	m_adsIcon.SetPosition(ADS_ICON_POS);
	m_adsIcon.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, ADS_ICON_ALPHA));
	m_adsIcon.Update();

	// 移動のヒント
	m_moveIcon.Init(MOVE_ICON_TEXTURE, ADS_ICON_WIDTH, ADS_ICON_HEIGHT);
	m_moveIcon.SetPivot(Vector2(0.5f, 0.5f));
	m_moveIcon.SetPosition(MOVE_ICON_POS);
	m_moveIcon.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, ADS_ICON_ALPHA));
	m_moveIcon.Update();

	// 射撃のヒント
	m_shotIcon.Init(SHOT_ICON_TEXTURE, ADS_ICON_WIDTH, ADS_ICON_HEIGHT);
	m_shotIcon.SetPivot(Vector2(0.5f, 0.5f));
	m_shotIcon.SetPosition(SHOT_ICON_POS);
	m_shotIcon.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, ADS_ICON_ALPHA));
	m_shotIcon.Update();

	// 倒した時の「+150」(ポイントの上)
	m_scorePopupFont.SetPosition(SCORE_POPUP_POS);
	m_scorePopupFont.SetText(L"");
	m_swingTimer = SWING_TIME;   // 最初は振っていない

	// 射撃のクールタイムの円ゲージ
	InitCooldownRing();

	// 弾をロード中に全部作っておく(撃つたびに作ると重くてカクつくため)
	for (auto& ball : m_balls)
	{
		ball.Create();
	}

	// 通常の画角を覚えておく(ADSで変えるため)
	m_defaultViewAngle = g_camera3D->GetViewAngle();
}

Player::~Player()
{
	// ADSで変えた画角を元に戻す(リザルト画面などに残らないように)
	g_camera3D->SetViewAngle(m_defaultViewAngle);
	g_camera3D->Update();
}

void Player::UpdateAds()
{
	// 右クリック(コントローラーはLB)を押している間ADS
	m_isAds = GameInput::IsAdsPress() || g_pad[0]->IsPress(enButtonLB1);

	// 0.0〜1.0の間をなめらかに動かす
	const float deltaTime = 1.0f / 60.0f;
	float target = m_isAds ? 1.0f : 0.0f;
	float step = ADS_SPEED * deltaTime;
	if (m_adsRate < target) { m_adsRate = fminf(m_adsRate + step, target); }
	if (m_adsRate > target) { m_adsRate = fmaxf(m_adsRate - step, target); }

	// 画角を狭くしてズーム(カメラの更新は GameCamera で行う)
	float rate = 1.0f + (ADS_FOV_RATE - 1.0f) * m_adsRate;

	// パワーアップした瞬間は、視界をグッと広げてから、なめらかに戻す
	if (m_powerUpPunchTimer > 0.0f)
	{
		m_powerUpPunchTimer -= deltaTime;
		if (m_powerUpPunchTimer < 0.0f) { m_powerUpPunchTimer = 0.0f; }
		float a = m_powerUpPunchTimer / POWER_UP_PUNCH_TIME;   // 1.0 → 0.0
		rate *= 1.0f + POWER_UP_PUNCH_RATE * a * a;
	}

	g_camera3D->SetViewAngle(m_defaultViewAngle * rate);
}

void Player::UpdateRapidFire()
{
	const float deltaTime = 1.0f / 60.0f;

	// 能力付与タイプ(金の凧)を倒したら、連射を始める
	if (Enemy::HasAbilityFlag())
	{
		Enemy::ResetAbilityFlag();
		m_rapidFireTimer = RAPID_FIRE_TIME;
		// 視界をグッと広げる演出は、酔いやすいのでやめた(画面の演出は PowerUpEffect)
		//  もう一度使いたい時は、下の行の // を消す
		//m_powerUpPunchTimer = POWER_UP_PUNCH_TIME;

		// クールタイム中なら、すぐ撃てるようにする
		if (m_shotCooldown > RAPID_FIRE_INTERVAL)
		{
			m_shotCooldown = RAPID_FIRE_INTERVAL;
		}
	}

	if (m_rapidFireTimer > 0.0f)
	{
		m_rapidFireTimer -= deltaTime;
		if (m_rapidFireTimer < 0.0f) { m_rapidFireTimer = 0.0f; }
	}
}

void Player::Update()
{
	// スタート前に店の外を歩いている間は、歩くことだけできる(撃てない)
	const bool isFreeWalk = GameSettings::IsFreeWalk();

	// 設定画面が開いている間と、スタート待ちの間は止める
	if (GameSettings::IsGameStopped() && isFreeWalk == false)
	{
		// 羽子板だけはカメラについていく(会話中に受け取った時の持ち上げアニメーションも進める)
		UpdatePaddleModel(GameSettings::IsMenuOpen() == false);
		return;
	}

	// 移動
	Move();

	// 回転処理(カメラの向き。羽子板の向きに使う)
	Rotation();

	if (isFreeWalk == false)
	{
		// ADS
		UpdateAds();

		// 能力付与(連射)
		UpdateRapidFire();
	}

	// ポイントと撃破数の表示
	UpdateScore();

	// 羽子板をカメラに合わせて動かす
	UpdatePaddleModel(true);

	// 射撃と球の更新は、カメラを動かした後に行う(UpdateAfterCamera)
}

void Player::GivePaddle()
{
	if (m_hasPaddle)
	{
		return;
	}
	m_hasPaddle = true;
	m_paddleRaiseTimer = 0.0f;   // 下から持ち上げる
	m_swingTimer = SWING_TIME;   // 振っていない状態から
}

void Player::ResetAfterPractice()
{
	// 飛んでいる弾を消す(本番が始まってから当たって、点が入らないように)
	for (auto& ball : m_balls)
	{
		ball.Cancel();
	}
	m_rapidFireTimer = 0.0f;
	m_shotCooldown = 0.0f;
	m_isCooldownRingVisible = false;

	// 得点と撃墜数の表示を 0 に戻す(数は Enemy::ResetDefeatedCount で 0 になっている)
	m_lastScore = 0;
	m_lastDefeated = 0;
	m_scorePopupTimer = 0.0f;
	m_defeatPopTimer = 0.0f;
	m_scoreFont.SetText(L"得点 0");
	m_defeatedCountFont.SetText(L"0");
	m_defeatIcon.SetScale(Vector3::One);
	m_defeatIcon.Update();
}

void Player::UpdatePaddleModel(bool advance)
{
	// 武器モデルを視点(カメラ)に固定する
	Vector3 camPos = g_camera3D->GetPosition();
	Vector3 camFwd = g_camera3D->GetForward();
	Vector3 camRight = g_camera3D->GetRight();
	Vector3 camUp = g_camera3D->GetUp();

	// ADS中は、狙いのじゃまにならないよう右下に下げる
	float weaponRight = 30.0f + 10.0f * m_adsRate;
	float weaponDown = 25.0f + 25.0f * m_adsRate;
	float weaponForward = 60.0f;

	// 羽子板のスイング: 撃った瞬間に、真ん中(羽根が飛ぶ所)へ向かって前に振り、ゆっくり戻す
	if (advance)
	{
		m_swingTimer += 1.0f / 60.0f;
		m_paddleRaiseTimer += 1.0f / 60.0f;
	}
	float swing = GetSwingRate();
	weaponRight -= 14.0f * swing;     // 真ん中に寄せる
	weaponDown -= 6.0f * swing;       // 少し上げる
	weaponForward += 18.0f * swing;   // 前に突き出す

	// 受け取った直後は、画面の下から持ち上げる(最後は勢いを落として、少し行きすぎてから止まる)
	float raise = fminf(m_paddleRaiseTimer / PADDLE_RAISE_TIME, 1.0f);   // 0.0 → 1.0
	float lift = 1.0f - (1.0f - raise) * (1.0f - raise) * (1.0f - raise);
	lift += 0.08f * sinf(raise * 3.1416f);                               // ちょっと行きすぎる
	weaponDown += 45.0f * (1.0f - lift);

	Vector3 weaponPos = camPos;
	weaponPos += camRight * weaponRight;   // 右にずらす
	weaponPos += camUp * -weaponDown;  // 下にずらす
	weaponPos += camFwd * weaponForward;   // 前にずらす

	m_modelRender.SetPosition(weaponPos);

	Quaternion modelOffset;
	modelOffset.SetRotationDegY(90.0f);  // 90, 180, -90 などを試す
	Quaternion finalRot = modelOffset;

	// スイングの回転(カメラから見た向きで回す)
	//  X軸: 羽子板の上側を前に倒す / Y軸: 面を真ん中のほうへ向ける
	Quaternion swingPitch, swingYaw;
	swingPitch.SetRotationDegX(SWING_PITCH_DEG * swing);
	swingYaw.SetRotationDegY(SWING_YAW_DEG * swing);
	finalRot.Multiply(swingPitch);
	finalRot.Multiply(swingYaw);

	finalRot.Multiply(rotation);
	m_modelRender.SetRotation(finalRot);

	m_modelRender.Update();
}

void Player::UpdateAfterCamera()
{
	// 設定画面が開いている間と、スタート待ちの間は止める
	if (GameSettings::IsGameStopped())
	{
		return;
	}

	// 店主がいない時など、羽子板をもらわずにゲームが始まったら、ここでわたす
	if (m_hasPaddle == false)
	{
		GivePaddle();
	}

	// 射撃（1回だけ）
	//  ここで撃つと、このフレームで動かした後のカメラの向きで弾が飛ぶ。
	//  (前は Update の中で撃っていたので、1フレーム前の向きで飛んでいた。
	//   ADS中はズームしているので、そのずれが大きく見えて、ねらった所に飛ばなかった)
	Shot();

	// 射撃のクールタイムの円ゲージ
	UpdateCooldownRing();

	// 球の更新(消えた球は、しまわれて次に使い回される)
	for (auto& ball : m_balls)
	{
		ball.Update();
	}
}

//std::vector<Ball*> m_balls;

	//Vector3 direction = g_camera3D->GetForward();

		// 発射位置
void Player::Shot()
{
	// クールタイムを減らす
	const float deltaTime = 1.0f / 60.0f;
	if (m_shotCooldown > 0.0f)
	{
		m_shotCooldown -= deltaTime;
	}

	// クールタイム中は撃てない
	if (m_shotCooldown > 0.0f)
	{
		return;
	}

	if (g_pad[0]->IsTrigger(enButtonA) || g_pad[0]->IsTrigger(enButtonRB2) || GameInput::IsShotTrigger())
	{
		// カメラの位置
		Vector3 cameraPosition = g_camera3D->GetPosition();

		// カメラの前方向
		Vector3 direction = g_camera3D->GetForward();

		// 発射方向を正規化
		direction.Normalize();

		// カメラの前方に球を生成
		Vector3 shotPosition = cameraPosition;
		shotPosition += direction * Ball::SPAWN_DISTANCE;

		// 使っていない球を探して撃つ(new しないので軽い)
		Ball* ball = nullptr;
		for (auto& b : m_balls)
		{
			if (b.IsDead())
			{
				ball = &b;
				break;
			}
		}
		if (ball == nullptr)
		{
			return;   // 全部飛んでいる(ふつうは起きない)
		}
		ball->Fire(shotPosition, direction, m_isAds);

		// 羽子板を振る(連射中は振っている途中でも最初から振りなおす)
		m_swingTimer = 0.0f;

		// 発射音を再生
		SoundSource* shotSE = NewGO<SoundSource>(0);
		shotSE->Init(0);
		shotSE->SetVolume(GameSettings::GetSeVolume());   // 設定画面の「効果音量」
		shotSE->Play(false);

		// クールタイムを開始(連射中は短い)
		m_shotCooldown = (m_rapidFireTimer > 0.0f) ? RAPID_FIRE_INTERVAL : m_shotInterval;
		m_shotCooldownTotal = m_shotCooldown;   // 円のゲージの割合に使う
	}


}

void Player::InitCooldownRing()
{
	// 小さな四角を円の上に並べる(上から時計回り)
	for (int i = 0; i < COOLDOWN_RING_NUM; i++)
	{
		SpriteRender& dot = m_cooldownRing[i];
		dot.Init("Assets/sprite/white.DDS", COOLDOWN_RING_DOT, COOLDOWN_RING_DOT);
		dot.SetPivot(Vector2(0.5f, 0.5f));
		// 角度: 真上(90度)から、時計回りに進む
		float deg = 90.0f - (i + 0.5f) * 360.0f / COOLDOWN_RING_NUM;
		float rad = deg * 3.14159265f / 180.0f;
		dot.SetPosition(Vector3(cosf(rad) * COOLDOWN_RING_RADIUS, sinf(rad) * COOLDOWN_RING_RADIUS, 0.0f));
		// 四角を円の向きに合わせて回す(角がそろって、なめらかな円に見える)
		Quaternion rot;
		rot.SetRotationDegZ(deg);
		dot.SetRotation(rot);
		dot.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 0.0f));
		dot.Update();
	}
}

void Player::UpdateCooldownRing()
{
	const float deltaTime = 1.0f / 60.0f;

	// 連射中は間隔が短すぎてチカチカするので出さない(連射のゲージは PowerUpEffect が出す)
	const bool isRapid = (m_rapidFireTimer > 0.0f);

	if (m_shotCooldown > 0.0f && isRapid == false)
	{
		// たまっている途中: 上から時計回りに光らせる
		m_isCooldownRingVisible = true;
		m_cooldownReadyTimer = 0.0f;
		float rate = 1.0f - m_shotCooldown / m_shotCooldownTotal;   // 0.0(撃った直後) → 1.0(撃てる)
		if (rate < 0.0f) { rate = 0.0f; }
		int lit = (int)(rate * COOLDOWN_RING_NUM);
		for (int i = 0; i < COOLDOWN_RING_NUM; i++)
		{
			if (i < lit)
			{
				// たまった所: 白(少し水色)
				m_cooldownRing[i].SetMulColor(Vector4(0.85f, 0.95f, 1.0f, 0.9f));
			}
			else
			{
				// まだの所: うすい黒(どこまでたまるか分かるように)
				m_cooldownRing[i].SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 0.4f));
			}
			// 位置は元の円の上(たまった時の演出で広げたのを戻す)
			float deg = 90.0f - (i + 0.5f) * 360.0f / COOLDOWN_RING_NUM;
			float rad = deg * 3.14159265f / 180.0f;
			m_cooldownRing[i].SetPosition(Vector3(cosf(rad) * COOLDOWN_RING_RADIUS, sinf(rad) * COOLDOWN_RING_RADIUS, 0.0f));
			m_cooldownRing[i].Update();
		}
		return;
	}

	if (m_isCooldownRingVisible == false)
	{
		return;
	}

	// たまった: 金色に光って、少し広がりながら消える(「撃てる!」の合図)
	m_cooldownReadyTimer += deltaTime;
	float t = m_cooldownReadyTimer / COOLDOWN_READY_TIME;   // 0.0 → 1.0
	if (t >= 1.0f || isRapid)
	{
		m_isCooldownRingVisible = false;
		return;
	}
	float alpha = 1.0f - t;
	float spread = 1.0f + 0.25f * t;
	for (int i = 0; i < COOLDOWN_RING_NUM; i++)
	{
		float deg = 90.0f - (i + 0.5f) * 360.0f / COOLDOWN_RING_NUM;
		float rad = deg * 3.14159265f / 180.0f;
		float r = COOLDOWN_RING_RADIUS * spread;
		m_cooldownRing[i].SetPosition(Vector3(cosf(rad) * r, sinf(rad) * r, 0.0f));
		m_cooldownRing[i].SetMulColor(Vector4(1.0f, 0.85f, 0.3f, alpha));
		m_cooldownRing[i].Update();
	}
}
void Player::Move()
{
	float speed = MOVE_SPEED;



	//xzの移動速度を0.0fにする。
	moveSpeed.x = 0.0f;
	moveSpeed.z = 0.0f;

	//左スティックの入力量を取得。
	Vector3 stickL;
	stickL.x = g_pad[0]->GetLStickXF();
	stickL.y = g_pad[0]->GetLStickYF();

	//スティックを倒していなければ、キーボード(WASD)の入力を使う。
	if (fabsf(stickL.x) < 0.001f && fabsf(stickL.y) < 0.001f)
	{
		Vector2 key = GameInput::GetMoveKey();
		stickL.x = key.x;
		stickL.y = key.y;
	}

	//カメラの前方向と右方向のベクトルを持ってくる。
	Vector3 forward = g_camera3D->GetForward();
	Vector3 right = g_camera3D->GetRight();
	//y方向には移動させない。
	forward.y = 0.0f;
	right.y = 0.0f;



	////Bボタンが押されたらダッシュ///////
	bool isDash =
		g_pad[0]->IsPress(enButtonB) ||
		g_pad[0]->IsPress(enButtonLB2) ||
		GameInput::IsDashPress();


	if (isDash)
	{
		speed *= 2.0f;
	}
	



	//左スティックの入力量とmoveSpeedRatioを乗算。
	right *= stickL.x * speed;
	forward *= stickL.y * speed;

	//移動速度にスティックの入力量を加算する。
	moveSpeed += right + forward;



	//地面に付いていたら。
	//(ジャンプはなくした。前は Xボタンかスペースキーで moveSpeed.y = 240.0f にしていた)
	if (characterController.IsOnGround())
	{
		//重力を無くす。
		moveSpeed.y = 0.0f;
	}
	//地面に付いていなかったら。
	else
	{
		//重力を発生させる。
		moveSpeed.y -= 11.5f;
	}

	//キャラクターコントローラーを使って座標を移動させる。
	position = characterController.Execute(moveSpeed, 1.0f / 60.0f);

	// ---- 崖から落ちない工夫 ----
	// ①崖のふち(x = -250)より谷側へは行けないようにする
	//   (見えない壁だと弾も当たって消えるので、プレイヤーの位置だけ止める)
	const float EDGE_LIMIT_X = -215.0f;
	if (position.x < EDGE_LIMIT_X)
	{
		position.x = EDGE_LIMIT_X;
		characterController.SetPosition(position);
	}

	// ②それでも落ちてしまったら、スタート位置に戻す
	const float FALL_LIMIT_Y = -300.0f;
	if (position.y < FALL_LIMIT_Y)
	{
		position = checkpointPos;
		moveSpeed = Vector3::Zero;
		characterController.SetPosition(position);
	}
}

void Player::Rotation()
{
	// カメラの前方向を取得
	Vector3 forward = g_camera3D->GetForward();
	forward.Normalize();

	// 左右の向き(ヨー)と上下の向き(ピッチ)を求める
	float yaw = atan2f(forward.x, forward.z);
	float pitch = -asinf(forward.y);

	Quaternion qY, qX;
	qY.SetRotationY(yaw);
	qX.SetRotationX(pitch);

	// 先に上下、次に左右の順で回転させる(羽子板の向きは UpdatePaddleModel でこれを使う)
	rotation = qX;
	rotation.Multiply(qY);
}

//描画処理。
void Player::Render(RenderContext& rc)
{
	// 羽子板は、店主からもらうまで出さない
	if (m_hasPaddle)
	{
		m_modelRender.Draw(rc);
	}
	// 射撃のクールタイムの円ゲージ
	if (m_hasPaddle && m_isCooldownRingVisible)
	{
		for (auto& dot : m_cooldownRing)
		{
			dot.Draw(rc);
		}
	}
	// 左下: 移動のヒント(最初から出す)
	m_moveIcon.Draw(rc);
	// 撃破数と、射撃・覗くのヒント(羽子板をもらって、ゲームが始まってから出す)
	if (m_hasPaddle)
	{
		m_shotIcon.Draw(rc);
		m_adsIcon.Draw(rc);
		m_defeatIcon.Draw(rc);
		m_defeatedCountFont.Draw(rc);
	}
	m_scoreFont.Draw(rc);
	if (m_scorePopupTimer > 0.0f)
	{
		m_scorePopupFont.Draw(rc);
	}

	// 球の描画
	for (auto& ball : m_balls)
	{
		ball.Render(rc);
	}
}