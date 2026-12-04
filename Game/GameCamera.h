#pragma once

class Player;

class GameCamera : public IGameObject
{
public:
	GameCamera();
	~GameCamera();
	bool Start();
	void Update();

	// 見ている向き(長さ1)。店主と話す時や、崖の前へ移動した時に使う
	Vector3 GetLookDirection() const
	{
		Vector3 dir = m_toCameraPos;
		dir.Normalize();
		dir *= -1.0f;
		return dir;
	}
	void SetLookDirection(const Vector3& dir)
	{
		m_toCameraPos = dir;
		m_toCameraPos.Normalize();
		m_toCameraPos *= -1.0f;
	}



	Player* m_player;	//プレイヤー。
	Vector3 m_toCameraPos;	//注視点から視点に向かうベクトル。

};