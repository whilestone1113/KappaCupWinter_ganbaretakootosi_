#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "GameCamera.h"
#include "MainMap.h"

bool Game::Start()
{

	//プレイヤーのオブジェクトを作る。
	player = NewGO<Player>(0, "player");


	// 次のGamem
	NewGO<MainMap>(0, "mainMap");



	//ゲームカメラのオブジェクトを作る。
	gameCamera = NewGO<GameCamera>(0, "gamecamera");

	return true;


}

void Game::Update()
{
	// g_renderingEngine->DisableRaytracing();
	
}

void Game::Render(RenderContext& rc)
{
	
}