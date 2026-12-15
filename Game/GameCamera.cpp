#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"
#include "Game.h"
#include "Input.h"
#include "GameSettings.h"
#include "Enemy.h"
#include "Ball.h"
#include "TrajectoryLine.h"

// マウスの標準の感度(1ピクセル動かした時に回る角度・度)。設定画面の「マウス感度」を掛ける
static const float MOUSE_SENSITIVITY = 0.12f;
// 右スティックの標準の感度(いっぱいに倒した時、1フレームで回る角度・度)。設定画面の「パッド感度」を掛ける
static const float PAD_SENSITIVITY_YAW = 6.0f;
static const float PAD_SENSITIVITY_PITCH = 5.0f;

// ADS中(のぞいている間)の感度(ふつうの何倍か)。コントローラーは、マウスよりほんの少しゆっくりにする
static const float ADS_SENSITIVITY_RATE = 0.5f;
static const float PAD_ADS_SENSITIVITY_RATE = 0.42f;

// ---- エイムアシスト(コントローラーの右スティックで、視点を動かしている間だけ) ----
//  1. 照準が凧の近くにある間は、視点がゆっくりになる(通りすぎにくい)
//  2. 凧に当たる向きへ、視点を少しだけ引きよせる
//  弱める・強める時は、ここの数字を変える(ASSIST_SLOW_RATE = 1.0、ASSIST_PULL_RATE = 0.0 で、アシストなし)
static const float ASSIST_RANGE_DEG = 2.0f;        // 凧の見た目の大きさより、何度外まで効くか
static const float ASSIST_RANGE_ADS_DEG = 1.25f;   // 〃(ADS中。ズームしているのでせまく)
static const float ASSIST_SLOW_RATE = 0.65f;       // 凧のまん中をねらっている時の、視点の速さ(ふつうの何倍か)
static const float ASSIST_PULL_RATE = 0.05f;       // 1フレームで、残りの角度の何割を引きよせるか
static const float ASSIST_PULL_MAX_DEG = 0.15f;    // 1フレームに引きよせる角度の上限
static const float ASSIST_MIN_Y = -1200.0f;        // これより下(雲海の中)の、見えない凧には効かない

static const float DEG_PER_RAD = 180.0f / 3.14159265f;



// スティックの入力を整える
//  deadZone : この傾き以下は無視する(0.0〜1.0)
//  curve    : 1.0 = そのまま、2.0 = 小さい傾きほどゆっくり
static void AdjustStick(float& x, float& y, float deadZone, float curve)
{
	// 傾きの強さ
	float mag = sqrtf(x * x + y * y);

	// デッドゾーンの中なら、入力なし
	if (mag < deadZone)
	{
		x = 0.0f;
		y = 0.0f;
		return;
	}
	if (mag > 1.0f)
	{
		mag = 1.0f;
	}

	// デッドゾーンの外を、0.0〜1.0に直す
	float t = (mag - deadZone) / (1.0f - deadZone);

	// 傾きに応じた速さにする
	float speed = powf(t, curve);

	// 向きはそのまま、強さだけ変える
	float len = sqrtf(x * x + y * y);
	x = x / len * speed;
	y = y / len * speed;
}


GameCamera::GameCamera()
{

}


GameCamera::~GameCamera()
{

}
bool GameCamera::Start()
{
	//注視点から視点までのベクトルを設定。
	//  最初は店の外から、屋台(+Z)を向く(店主に話しかけてから、崖の前へ移動する)
	//  崖の前では、谷(-X)を向く: (1, 0, 0)(Shopkeeper が移動の時に向きを変える)
	m_toCameraPos.Set(0.0f, 0.0f, -1.0f);


	//プレイヤーのインスタンスを探す。
	m_player = FindGO<Player>("player");

	//カメラのニアクリップとファークリップを設定する。
	g_camera3D->SetNear(10.0f);
	g_camera3D->SetFar(30000.0f);

	return true;
}
bool GameCamera::FindAimAssistTarget(Vector3& aimDir, float& strength) const
{
	const Vector3 look = GetLookDirection();
	Vector3 eye = m_player->GetPosition();
	eye.y += 80.0f;
	eye += m_toCameraPos;

	const bool isAds = m_player->IsAds();
	const bool isHitscan = m_player->HasAbility(Player::enAbility_Hitscan);
	const float rangeDeg = ASSIST_RANGE_DEG + (ASSIST_RANGE_ADS_DEG - ASSIST_RANGE_DEG) * m_player->GetAdsRate();

	strength = 0.0f;
	Vector3 targetPos;
	for (const Enemy* enemy : Enemy::GetList())
	{
		// 紫の凧は、当てると減点なのでねらわない
		if (enemy->IsAlive() == false || enemy->IsPurple())
		{
			continue;
		}
		const Vector3 center = enemy->GetBodyCenter();
		if (center.y < ASSIST_MIN_Y)
		{
			continue;
		}
		const float distance = (center - eye).Length();
		if (distance < Ball::SPAWN_DISTANCE * 2.0f)
		{
			continue;
		}

		// 弾が当たる向き。届くまでに凧が動く分と、弾が落ちる分だけずらす(Ball と同じ計算)
		//  (即着弾の能力の時は、まっすぐすぐ届くので、そのまま)
		Vector3 aimPos = center;
		if (isHitscan == false)
		{
			const float time = (distance - Ball::SPAWN_DISTANCE) / Ball::GetSpeed(isAds);
			if (time > Ball::LIFE_TIME)
			{
				continue;   // 弾が届かない
			}
			aimPos += enemy->GetVelocity() * time;
			aimPos.y += 0.5f * Ball::GetGravity(isAds) * time * (time + Ball::DELTA_TIME) - Ball::HIT_OFFSET_Y;
		}
		Vector3 dir = aimPos - eye;
		dir.Normalize();

		// 今の向きから何度ずれているか。範囲のはしで 0.0、ぴったりで 1.0
		const float angleDeg = acosf(fmaxf(-1.0f, fminf(1.0f, look.Dot(dir)))) * DEG_PER_RAD;
		const float sizeDeg = atanf(enemy->GetBodyHalfHeight() / distance) * DEG_PER_RAD;
		const float rate = 1.0f - angleDeg / (sizeDeg + rangeDeg);
		if (rate > strength)
		{
			strength = rate;
			aimDir = dir;
			targetPos = center;
		}
	}
	if (strength <= 0.0f)
	{
		return false;
	}

	// ペナルティタイプ(紫の凧)に照準が合っている時や、ねらう先の手前に紫の凧がいる時は効かない
	//  (後ろにいる凧へのアシストで、紫の凧に当ててしまわないように)
	const float targetDistance = (targetPos - eye).Length();
	for (const Enemy* enemy : Enemy::GetList())
	{
		if (enemy->IsAlive() && enemy->IsPurple()
			&& (enemy->IsCrossLine(eye, eye + look * targetDistance)
				|| enemy->IsCrossLine(eye, eye + aimDir * targetDistance)
				|| enemy->IsCrossLine(eye, targetPos)))
		{
			return false;
		}
	}

	// 崖や屋台の向こうで見えない凧には効かない
	Vector3 hitPos;
	return TrajectoryLine::RayTestStage(eye, targetPos, hitPos) == false;
}

void GameCamera::Update()
{
	// 設定画面が開いている間と、スタート待ち(カウントダウン中)は、マウスやスティックで視点を動かさない
	//  ※ここで return すると、カメラが一度も置かれずに最初の向き(崖のほう)にならないので、
	//    入力だけ無視して、カメラは毎フレーム置く
	//  (スタート前に店の外を歩いている間は、視点を動かせる)
	const bool isStopped = GameSettings::IsGameStopped() && GameSettings::IsFreeWalk() == false;

	//カメラを更新。
	//注視点を計算する。
	Vector3 target = m_player->GetPosition();
	//プレイヤの足元からちょっと上を注視点とする。
	target.y += 80.0f;

	Vector3 toCameraPosOld = m_toCameraPos;
	//パッドの入力を使ってカメラを回す。
	float x = g_pad[0]->GetRStickXF();
	float y = g_pad[0]->GetRStickYF();
	AdjustStick(x, y, 0.35f, 4.0f);

	//スティックとマウスの回す角度(度)を合わせる。
	//マウスは下に動かすとプラスなので、上下は符号を逆にする。
	Vector2 mouse = GameInput::GetMouseDelta();
	float mouseSens = MOUSE_SENSITIVITY * GameSettings::GetMouseSensitivity();
	float padSens = GameSettings::GetPadSensitivity();
	//ADS中(ズーム中)は、視点がゆっくり動くようにする(遠くを狙いやすく)
	const float adsRate = m_player->GetAdsRate();
	mouseSens *= 1.0f + (ADS_SENSITIVITY_RATE - 1.0f) * adsRate;
	padSens *= 1.0f + (PAD_ADS_SENSITIVITY_RATE - 1.0f) * adsRate;

	//エイムアシスト: 凧の近くをねらっている間は、スティックの視点をゆっくりにする
	Vector3 assistDir;
	float assistStrength = 0.0f;
	const bool isStickInput = (x != 0.0f || y != 0.0f);
	const bool isAssist = isStickInput && GameInput::IsUsingPad() && GameSettings::IsGameStopped() == false
		&& FindAimAssistTarget(assistDir, assistStrength);
	if (isAssist)
	{
		padSens *= 1.0f + (ASSIST_SLOW_RATE - 1.0f) * assistStrength;
	}

	float yawDeg = PAD_SENSITIVITY_YAW * padSens * x + mouse.x * mouseSens;     //左右感度
	float pitchDeg = PAD_SENSITIVITY_PITCH * padSens * y - mouse.y * mouseSens; //上下感度
	if (isStopped)
	{
		yawDeg = 0.0f;
		pitchDeg = 0.0f;
	}

	//Y軸周りの回転
	Quaternion qRot;
	qRot.SetRotationDeg(Vector3::AxisY, yawDeg);
	qRot.Apply(m_toCameraPos);
	//X軸周りの回転。
	Vector3 axisX;
	axisX.Cross(Vector3::AxisY, m_toCameraPos);
	axisX.Normalize();
	qRot.SetRotationDeg(axisX, pitchDeg);
	qRot.Apply(m_toCameraPos);

	//エイムアシスト: 弾が当たる向きへ、少しだけ引きよせる
	//  (isAssist は、右スティックを動かしている間だけ true。はなしたら、ADS中でもすぐに止まる)
	if (isAssist)
	{
		const Vector3 look = GetLookDirection();
		const float angleDeg = acosf(fmaxf(-1.0f, fminf(1.0f, look.Dot(assistDir)))) * DEG_PER_RAD;
		if (angleDeg > 0.01f)
		{
			const float pullDeg = fminf(angleDeg * ASSIST_PULL_RATE, ASSIST_PULL_MAX_DEG);
			SetLookDirection(look + (assistDir - look) * (pullDeg / angleDeg));
		}
	}

	//カメラの回転の上限をチェックする。
	//注視点から視点までのベクトルを正規化する。
	//正規化すると、ベクトルの大きさが１になる。
	//大きさが１になるということは、ベクトルから強さがなくなり、方向のみの情報となるということ。
	Vector3 toPosDir = m_toCameraPos;
	toPosDir.Normalize();
	if (toPosDir.y < -0.99f) {
		//カメラが上向きすぎ。
		m_toCameraPos = toCameraPosOld;
	}
	else if (toPosDir.y > 0.99f) {
		//カメラが下向きすぎ。
		m_toCameraPos = toCameraPosOld;
	}

	//視点を計算する。
	Vector3 pos = target + m_toCameraPos;
	//メインカメラに注視点と視点を設定する。
	g_camera3D->SetTarget(target);
	g_camera3D->SetPosition(pos);

	//カメラの更新。
	g_camera3D->Update();

	//カメラを動かした後で、プレイヤーが弾を撃つ(予測線と同じ向きで飛ぶように)
	m_player->UpdateAfterCamera();
}
