#pragma once
#include <vector>
#include "Ball.h"
#include "gameObject/IGameObject.h"
#include "Enemy.h"
class Player : public IGameObject
{
public:
	Player();
	~Player();
	//更新処理。
	void Update();

	//球の処理
	void Shot();

	//描画処理。
	void Render(RenderContext& rc);
	//移動処理。
	void Move();
	//回転処理。
	void Rotation();
	//ステート管理。
	void ManageState();


	Vector3 GetPosition() const
	{
		return position;
	}

	// ADS(右クリックで覗き込み)
	bool IsAds() const { return m_isAds; }               // 今ADSボタンを押しているか(弾の飛び方に使う)
	float GetAdsRate() const { return m_adsRate; }       // 0.0(通常)〜1.0(ADS) なめらかに変わる

private:
	// ADSと能力付与(連射)の更新
	void UpdateAds();
	void UpdateRapidFire();

	// 球の置き場(ロード中に全部作っておき、使い回す = ラグ対策)
	//  連射中(0.1秒ごと)でも、弾が消えるまで2秒なので20発あれば足りる
	static constexpr int BALL_POOL_SIZE = 24;
	Ball m_balls[BALL_POOL_SIZE];

	float m_shotCooldown = 0.0f;        // 次に撃てるまでの残り時間(秒)
	const float m_shotInterval = 0.5f;  // 弾を撃つ間隔(秒)

	// 能力付与タイプ(金の凧)を倒した後の連射
	static constexpr float RAPID_FIRE_INTERVAL = 0.1f;  // 連射中の弾を撃つ間隔(秒)
	static constexpr float RAPID_FIRE_TIME = 5.0f;      // 連射が続く時間(秒)
	float m_rapidFireTimer = 0.0f;                      // 連射の残り時間
	FontRender m_rapidFireFont;                         // 「RAPID 4.2」の表示

	// ADS
	static constexpr float ADS_FOV_RATE = 0.5f;   // ADS中の画角(通常の何倍か。小さいほどズーム)
	static constexpr float ADS_SPEED = 8.0f;      // ADSに切り替わる速さ(大きいほど速い)
	bool  m_isAds = false;
	float m_adsRate = 0.0f;
	float m_defaultViewAngle = 0.0f;              // 通常の画角(最初に覚えておく)



	FontRender m_XYZfontRender;  //座標を写すフォント

	Vector3 position;			//座標。

	FontRender m_defeatedCountFont;//撃破回数表示
	FontRender m_scoreFont;        // ポイント表示
	FontRender m_scorePopupFont;   // 倒した時の「+150」
	int   m_lastScore = 0;         // 前のフレームのポイント(増えたらポップアップを出す)
	float m_scorePopupTimer = 0.0f;
	static constexpr float SCORE_POPUP_TIME = 1.0f;   // 「+150」を出しておく時間(秒)
	void UpdateScore();

	// 羽子板のスイング(撃った時に、羽根(弾)を打つように振る)
	static constexpr float SWING_TIME = 0.25f;   // 1回振るのにかかる時間(秒)
	float m_swingTimer = 0.0f;                   // 振り始めてからの時間(SWING_TIME以上なら振っていない)
	float GetSwingRate() const;                  // 0.0(構え) 〜 1.0(一番前まで振った)

	Vector3 checkpointPos;
	Vector3 moveSpeed;		//移動速度。

	CharacterController characterController;  //キャラクターコントローラー。
	int playerState = 0;	//プレイヤーのステート(状態)を表す変数。

	Quaternion rotation;  //クォータニオン。
	
	//メンバ変数。
	ModelRender m_modelRender;	//モデルレンダ―。


};

