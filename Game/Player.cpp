#include "stdafx.h"
#include "Player.h"
#include "Game.h"
//#include "GameCamera.h"
  //メイン

float moveSpeedRatio = 300.0f; //移動速度(300.0f)



Player::Player()
{
	m_modelRender.Init("Assets/modelData/unityChan.tkm");

	position = { 150.0f, 25.0f, -100.0f }; // プレイヤーのスタート地点
	moveSpeed = Vector3::Zero;
	checkpointPos = position;

	//キャラコンを初期化する。
	characterController.Init(25.0f, 75.0f, position);


}

Player::~Player()
{

}

void Player::Update()
{   
	
		
	
	// 移動
	Move(); 

	//回転処理。
	Rotation();

	//ステート管理。
	ManageState();


	m_modelRender.SetPosition(position);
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

	//カメラの前方向と右方向のベクトルを持ってくる。
	Vector3 forward = g_camera3D->GetForward();
	Vector3 right = g_camera3D->GetRight();
	//y方向には移動させない。
	forward.y = 0.0f;
	right.y = 0.0f;



	////Bボタンが押されたらダッシュ///////
	bool isDash =
		g_pad[0]->IsPress(enButtonB) ||
		g_pad[0]->IsPress(enButtonRB2);
	float speed_2 = moveSpeedRatio;

	if (isDash)
	{
		speed_2 *= 2.0f;
	}



	//左スティックの入力量とmoveSpeedRatioを乗算。
	right *= stickL.x * speed;
	forward *= stickL.y * speed;

	//移動速度にスティックの入力量を加算する。
	moveSpeed += right + forward;




	//地面に付いていたら。
	if (characterController.IsOnGround())
	{

		//重力を無くす。
		moveSpeed.y = 0.0f;

		////Aボタンが押されたら。
		//if (g_pad[0]->IsTrigger(enButtonA))
		//{
		//	//ジャンプさせる。
		//	moveSpeed.y = 240.0f;
		//

	}

	//地面に付いていなかったら。
	else
	{
		//重力を発生させる。
		moveSpeed.y -= 11.5f;


	}

	//キャラクターコントローラーを使って座標を移動させる。
	position = characterController.Execute(moveSpeed, 1.0f / 60.0f);
}

void Player::Rotation()
{
	//xかzの移動速度があったら(スティックの入力があったら)。
	if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		//キャラクターの方向を変える。
		rotation.SetRotationYFromDirectionXZ(moveSpeed);
		//絵描きさんに回転を教える。
		m_modelRender.SetRotation(rotation);
	}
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
}