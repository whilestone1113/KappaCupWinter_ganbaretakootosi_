#include "stdafx.h"
#include "Player.h"
#include "Game.h"
#include <vector>
#include "Ball.h"
#include "Enemy.h"
#include "Input.h"
#include "GameSettings.h"

//#include "GameCamera.h"
  //メイン

float moveSpeedRatio = 300.0f; //移動速度(300.0f)

namespace
{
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
		m_scorePopupFont.SetPosition(Vector3(600.0f, -320.0f + (1.0f - rate) * 30.0f, 0.0f));
		// 文字は色に透明度を掛けておく
		m_scorePopupFont.SetColor(Vector4(1.0f * alpha, 0.85f * alpha, 0.3f * alpha, alpha));
	}

	wchar_t text[64];
	swprintf_s(text, L"SCORE: %d", score);
	m_scoreFont.SetText(text);
	swprintf_s(text, L"DEFEAT: %d", Enemy::GetDefeatedCount());
	m_defeatedCountFont.SetText(text);
}



Player::Player()
{
	m_modelRender.Init("Assets/hane_model/iata.tkm");

	// Playerクラスのメンバー変数 rotation を設定
	rotation.SetRotationDegX(0.0f);
	m_modelRender.SetRotation(rotation);


	//position = { -1420.0f, 55.0f, 800.0f };
	// 屋台(凧落とし屋)のカウンターの後ろ。最初は谷のほう(-X)を向いている
	//position = { -130.0f, 5.0f, 0.0f };   // 前の屋台(崖のふち)のカウンターの後ろ
	// 屋台(凧落とし屋)のカウンターの後ろ。屋台は広場の右(+Z)がわにあり、広場のまん中(-Z)を向いている
	//  ※屋台の位置は Game/MapGen/gen_stage.py の YATAI_CENTER_X / YATAI_CENTER_Z
	//position = { 690.0f, 5.0f, 852.5f };
	// スタート前は店の外(カウンターの前)にいる。店主と話したら、崖の前へ移動する(WarpToPlayPosition)
	position = INTRO_START_POS;



	moveSpeed = Vector3::Zero;
	checkpointPos = PLAY_POS;   // 落ちた時は崖の前に戻す

	characterController.Init(25.0f, 75.0f, position);

	// モデルの初期位置を設定
	m_modelRender.SetPosition(position);


	// 効果音(0番:発射音、10番:命中音)は Title::Start で最初の1回だけ登録している

	// 画面右下: ポイント、その下に撃破数
	m_scoreFont.SetPosition(Vector3(600.0f, -380.0f, 0.0f));
	m_scoreFont.SetScale(1.1f);
	m_defeatedCountFont.SetPosition(Vector3(600.0f, -440.0f, 0.0f));//撃破数表示位置
	m_defeatedCountFont.SetScale(0.8f);
	m_scoreFont.SetText(L"SCORE: 0");
	m_defeatedCountFont.SetText(L"DEFEAT: 0");

	// 倒した時の「+150」(ポイントの上)
	m_scorePopupFont.SetPosition(Vector3(600.0f, -320.0f, 0.0f));
	m_scorePopupFont.SetText(L"");
	m_swingTimer = SWING_TIME;   // 最初は振っていない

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
		return;
	}

	// 移動
	Move();

	// 回転処理
	Rotation();

	// ステート管理
	ManageState();

	if (isFreeWalk == false)
	{
		// ADS
		UpdateAds();

		// 能力付与(連射)
		UpdateRapidFire();
	}

	// 座標表示
	/*wchar_t XYZtext[256];

	swprintf_s(
		XYZtext, 256,
		L"Player X=%.1f Y=%.1f Z=%.1f",
		position.x,
		position.y,
		position.z
	);

	m_XYZfontRender.SetText(XYZtext);*/



	// ポイントと撃破数の表示
	UpdateScore();

	//// プレイヤーモデルの表示位置
	//Vector3 modelPosition = position;

	//// モデルを上に移動
	//modelPosition.y += 100.0f;

	//// モデルに位置を設定する
	//m_modelRender.SetPosition(modelPosition);

	// プレイヤーモデルをプレイヤー座標に合わせる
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
	m_swingTimer += 1.0f / 60.0f;
	float swing = GetSwingRate();
	weaponRight -= 14.0f * swing;     // 真ん中に寄せる
	weaponDown -= 6.0f * swing;       // 少し上げる
	weaponForward += 18.0f * swing;   // 前に突き出す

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



	//m_modelRender.SetPosition(modelPosition);
	// 射撃と球の更新は、カメラを動かした後に行う(UpdateAfterCamera)
}

void Player::UpdateAfterCamera()
{
	// 設定画面が開いている間と、スタート待ちの間は止める
	if (GameSettings::IsGameStopped())
	{
		return;
	}

	// 射撃（1回だけ）
	//  ここで撃つと、このフレームで動かした後のカメラの向きで弾が飛ぶ。
	//  (前は Update の中で撃っていたので、1フレーム前の向きで飛んでいた。
	//   ADS中はズームしているので、そのずれが大きく見えて、ねらった所に飛ばなかった)
	Shot();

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
	}


}
void Player::Move()
{
	float speed = moveSpeedRatio;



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
	//(Aボタンは射撃に使うので、ジャンプはXボタンかスペースキー)
	if (characterController.IsOnGround())
	{
		//重力を無くす。
		moveSpeed.y = 0.0f;

		//Xボタンかスペースキーが押されたら。
		if (g_pad[0]->IsTrigger(enButtonX) || GameInput::IsJumpTrigger())
		{
			//ジャンプさせる。
			moveSpeed.y = 240.0f;
		}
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

	// 先に上下、次に左右の順で回転させる
	rotation = qX;
	rotation.Multiply(qY);

	// モデルに回転を反映
	m_modelRender.SetRotation(rotation);
}
//ステート管理(見た目の状態）。
void Player::ManageState()
{
	//地面に付いていなかったら。
	if (characterController.IsOnGround() == false)
	{
		//ステートを1(ジャンプ中)にする。
		playerState = 1;
		//ここでManageStateの処理を終わらせる。
		return;
	}

	//地面に付いていたら。
	//xかzの移動速度があったら(スティックの入力があったら)。
	if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		//ステートを2(歩き)にする。
		playerState = 2;
	}
	//xとzの移動速度が無かったら(スティックの入力が無かったら)。
	else
	{
		//ステートを0(待機)にする。
		playerState = 0;
	}
}

//描画処理。
void Player::Render(RenderContext& rc)
{

	m_modelRender.Draw(rc);
	m_XYZfontRender.Draw(rc);//座標表示
	m_defeatedCountFont.Draw(rc);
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