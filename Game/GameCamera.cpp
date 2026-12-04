#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"
#include "Game.h"
#include "Input.h"
#include "GameSettings.h"

// マウスの標準の感度(1ピクセル動かした時に回る角度・度)。設定画面の「マウス感度」を掛ける
static const float MOUSE_SENSITIVITY = 0.12f;
// 右スティックの標準の感度(いっぱいに倒した時、1フレームで回る角度・度)。設定画面の「パッド感度」を掛ける
static const float PAD_SENSITIVITY_YAW = 6.0f;
static const float PAD_SENSITIVITY_PITCH = 5.0f;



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
	float yawDeg = PAD_SENSITIVITY_YAW * padSens * x + mouse.x * mouseSens;     //左右感度
	float pitchDeg = PAD_SENSITIVITY_PITCH * padSens * y - mouse.y * mouseSens; //上下感度
	if (isStopped)
	{
		yawDeg = 0.0f;
		pitchDeg = 0.0f;
	}

	//ADS中(ズーム中)は、視点がゆっくり動くようにする(遠くを狙いやすく)
	const float ADS_SENSITIVITY_RATE = 0.5f;
	float sens = 1.0f + (ADS_SENSITIVITY_RATE - 1.0f) * m_player->GetAdsRate();
	yawDeg *= sens;
	pitchDeg *= sens;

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
