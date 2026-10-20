#pragma once
#include "gameObject/IGameObject.h"
class Player : public IGameObject
{
public:
	Player();
	~Player();
	//更新処理。
	void Update();
	//描画処理。
	void Render(RenderContext& rc);
	//移動処理。
	void Move();
	//回転処理。
	void Rotation();
	//ステート管理。
	void ManageState();


	Vector3 position;			//座標。
	Vector3 checkpointPos;
	Vector3 moveSpeed;		//移動速度。
	CharacterController characterController;  //キャラクターコントローラー。
	int playerState = 0;	//プレイヤーのステート(状態)を表す変数。

	Quaternion rotation;  //クォータニオン。
	//メンバ変数。
	ModelRender m_modelRender;	//モデルレンダ―。

};

