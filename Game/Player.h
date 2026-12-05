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


	Vector3 GetPosition() const
	{
		return position;
	}

	// ゲームをする所(崖のふちの前)へ移動する。店主との会話が終わった時に呼ぶ
	void WarpToPlayPosition();

	// 羽子板をわたす(店主との会話が終わった時に呼ぶ)。それまでは羽子板を持っていない(見えない・撃てない)
	void GivePaddle();
	bool HasPaddle() const { return m_hasPaddle; }

	// 試し打ちが終わった時に呼ぶ。飛んでいる弾・連射・得点の表示を、本番の前の状態に戻す
	void ResetAfterPractice();

	// ADS(右クリックで覗き込み)
	bool IsAds() const { return m_isAds; }               // 今ADSボタンを押しているか(弾の飛び方に使う)
	float GetAdsRate() const { return m_adsRate; }       // 0.0(通常)〜1.0(ADS) なめらかに変わる

	// 能力付与(連射)の残り時間(秒)。0なら連射していない。演出(PowerUpEffect)が使う
	float GetRapidFireTimer() const { return m_rapidFireTimer; }
	static constexpr float RAPID_FIRE_TIME = 5.0f;      // 連射が続く時間(秒)

private:
	// ADSと能力付与(連射)の更新
	void UpdateAds();
public:
	// カメラを動かした後に呼ぶ(GameCamera::Update の最後)。射撃と球の更新
	//  予測線(TrajectoryLine)と同じ、このフレームのカメラの向きで撃つため
	void UpdateAfterCamera();
private:
	void UpdateRapidFire();

	// 球の置き場(ロード中に全部作っておき、使い回す = ラグ対策)
	//  連射中(0.1秒ごと)でも、弾が消えるまで2秒なので20発あれば足りる
	static constexpr int BALL_POOL_SIZE = 24;
	Ball m_balls[BALL_POOL_SIZE];

	float m_shotCooldown = 0.0f;        // 次に撃てるまでの残り時間(秒)
	const float m_shotInterval = 0.5f;  // 弾を撃つ間隔(秒)

	// 射撃のクールタイムを、画面の真ん中(ねらう所)の周りに円のゲージで見せる
	//  小さな点を円に並べて、上から時計回りに光らせていく。たまったら一瞬光って消える
	static constexpr int   COOLDOWN_RING_NUM = 48;        // 円の点の数
	static constexpr float COOLDOWN_RING_RADIUS = 34.0f;  // 円の半径
	static constexpr float COOLDOWN_RING_DOT = 4.5f;      // 点の大きさ
	static constexpr float COOLDOWN_READY_TIME = 0.25f;   // たまった時に光って消えるまでの時間(秒)
	SpriteRender m_cooldownRing[COOLDOWN_RING_NUM];
	float m_shotCooldownTotal = 0.5f;   // 最後に撃った時のクールタイムの長さ(ゲージの割合に使う)
	float m_cooldownReadyTimer = 0.0f;  // たまってからの時間(光って消える演出)
	bool  m_isCooldownRingVisible = false;
	void InitCooldownRing();
	void UpdateCooldownRing();

	// 能力付与タイプ(金の凧)を倒した後の連射
	static constexpr float RAPID_FIRE_INTERVAL = 0.1f;  // 連射中の弾を撃つ間隔(秒)
	float m_rapidFireTimer = 0.0f;                      // 連射の残り時間
	// (残り時間の表示とパワーアップの演出は PowerUpEffect が行う)

	// パワーアップした瞬間に、視界をグッと広げる演出
	static constexpr float POWER_UP_PUNCH_TIME = 0.45f;   // 元に戻るまでの時間(秒)
	static constexpr float POWER_UP_PUNCH_RATE = 0.12f;   // 画角を何割広げるか
	float m_powerUpPunchTimer = 0.0f;

	// ADS
	static constexpr float ADS_FOV_RATE = 0.5f;   // ADS中の画角(通常の何倍か。小さいほどズーム)
	static constexpr float ADS_SPEED = 8.0f;      // ADSに切り替わる速さ(大きいほど速い)
	bool  m_isAds = false;
	float m_adsRate = 0.0f;
	float m_defaultViewAngle = 0.0f;              // 通常の画角(最初に覚えておく)


	Vector3 position;			//座標。

	FontRender m_defeatedCountFont;//撃破回数表示(数だけ。黄色い丸のアイコンの右)
	SpriteRender m_defeatIcon;     // 撃破数のアイコン(黄色い丸に、凧が墜落する絵)
	int   m_lastDefeated = 0;      // 前のフレームの撃破数(増えたらアイコンをポンと大きくする)
	float m_defeatPopTimer = 0.0f;
	SpriteRender m_adsIcon;        // 覗く(ADS)のヒント(のぞき目のマーク +「覗く」「右クリック・R3」)
	SpriteRender m_shotIcon;       // 射撃のヒント(羽根の絵 +「射撃」「左クリック・R2」)。左下
	SpriteRender m_moveIcon;       // 移動のヒント(走る人の絵 +「移動」「WASD・左スティック」)。左下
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

	// 羽子板を持っているか(店主に話しかけるまでは持っていない)
	bool  m_hasPaddle = false;
	// 羽子板を受け取った時に、下から持ち上げるアニメーション
	static constexpr float PADDLE_RAISE_TIME = 0.6f;   // 持ち上げるのにかかる時間(秒)
	float m_paddleRaiseTimer = 0.0f;                   // 受け取ってからの時間
	// 羽子板のモデルを、カメラに合わせて動かす(advance = false なら時間を進めない)
	void UpdatePaddleModel(bool advance);

	Vector3 checkpointPos;
	Vector3 moveSpeed;		//移動速度。

	CharacterController characterController;  //キャラクターコントローラー。

	Quaternion rotation;  //クォータニオン。
	
	//メンバ変数。
	ModelRender m_modelRender;	//モデルレンダ―。


};

