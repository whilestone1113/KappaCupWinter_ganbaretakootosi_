#pragma once

#include "Level3DRender/LevelRender.h"

class Player;
class GameCamera; 
class MainMap;

class Game : public IGameObject
{
public:
	Game() {}
	~Game() {}
	bool Start();
	void Update();
	void Render(RenderContext& rc);

	Player* player;			//プレイヤー。
	GameCamera* gameCamera;			//ゲームカメラ。
private:
	
};

