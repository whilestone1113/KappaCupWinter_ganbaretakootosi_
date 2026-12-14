#pragma once
#include <vector>
#include <random>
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

	// 試し打ちが終わった時に呼ぶ。飛んでいる弾・能力・得点の表示を、本番の前の状態に戻す
	void ResetAfterPractice();

	// ADS(右クリックで覗き込み)
	bool IsAds() const { return m_isAds; }               // 今ADSボタンを押しているか(弾の飛び方に使う)
	float GetAdsRate() const { return m_adsRate; }       // 0.0(通常)〜1.0(ADS) なめらかに変わる

	// ---- 能力付与(金の凧を倒すと、どれか1つをしばらく使える) ----
	//  能力は重ねて使える(連射中に散弾をもらうと、散弾を連射できる)。それぞれ別に時間が減る
	enum AbilityType
	{
		enAbility_None,      // 能力なし(ふつうの羽根)
		enAbility_Rapid,     // 連射: 撃つ間隔がとても短くなる
		enAbility_Shotgun,   // 散弾: 1回で羽根が5つ、広がって飛ぶ
		enAbility_Hitscan,   // 即着弾: 撃った瞬間に、ねらった所へまっすぐ当たる(落ちない)
		enAbility_Num
	};
	// その能力を今使えるか(「神の羽子板」の時は、いつでも全部使える)
	bool HasAbility(AbilityType type) const;
	// 残り時間(秒。0なら金の凧でもらった能力はない。「神の羽子板」の時はいつも0)
	float GetAbilityTimer(AbilityType type) const { return m_abilityTimers[type]; }
	// どれか1つでも使えるか(「神の羽子板」の時は true)
	bool HasAnyAbility() const;
	// 一番最後にもらった能力(PowerUpEffect が「〇〇パワーアップ！」に使う)
	AbilityType GetLastGrantedAbility() const { return m_lastAbility; }
	// 使える能力の中で、一番最後にもらったもの(ふちの光などの色に使う)。なければ enAbility_None
	AbilityType GetLatestActiveAbility() const;
	// 能力をもらった回数(PowerUpEffect が、増えたら「〇〇パワーアップ！」を出す)
	int GetAbilityGrantCount() const { return m_abilityGrantCount; }

	// 能力ごとの設定(名前・続く時間・色)。演出(PowerUpEffect)や予測線も使う
	static const wchar_t* GetAbilityName(AbilityType type);   // 「連射」「散弾」「即着弾」
	static float GetAbilityTime(AbilityType type);
	static Vector3 GetAbilityColor(AbilityType type);

	// 散弾の羽根の数と、i番目の羽根の向き(0 = まん中。予測線が広がりの印を出すのにも使う)
	static constexpr int SHOTGUN_PELLET_NUM = 5;
	Vector3 GetPelletDirection(int index) const;

	// 即着弾で、direction の向きに撃ったらどこに当たるか(予測線も同じ計算を使う)
	//  start = 線の始まり、end = 当たる所(何にも当たらなければ届く一番遠い所)
	//  hitEnemy = 凧に当たるか、target = 当たる凧(いらなければ nullptr)。何かに当たれば true
	bool FindHitscanTarget(const Vector3& direction, Vector3& start, Vector3& end, bool& hitEnemy, Enemy** target) const;

private:
	// ADSの更新
	void UpdateAds();
public:
	// カメラを動かした後に呼ぶ(GameCamera::Update の最後)。射撃と球の更新
	//  予測線(TrajectoryLine)と同じ、このフレームのカメラの向きで撃つため
	void UpdateAfterCamera();
private:
	// 能力付与(金の凧を倒したら能力をもらう・残り時間を減らす)
	void UpdateAbility();
	// 羽根を1つ飛ばす(使っていない羽根がなければ false)
	bool FireBall(const Vector3& direction);
	// 即着弾: direction の向きに、その場で当たりを調べて、光の線を出す(index = 光の線の番号)
	void FireHitscan(const Vector3& direction, int index);
	// 即着弾の光の線(撃ってから少しの間、羽子板から当たった所までを光らせる)
	void UpdateHitscanBeam();

	// 球の置き場(ロード中に全部作っておき、使い回す = ラグ対策)
	//  弾が消えるまで2秒。連射(0.1秒ごと)なら20発、散弾(0.45秒ごとに5つ)なら25発で足りる
	//  連射と散弾を重ねると 0.1秒ごとに5つ出るので足りなくなるが、その時は一番古い弾を使い回す
	//  (弾を増やしすぎると、読み込みとタイトルへ戻る時が重くなって、画面が固まる)
	static constexpr int BALL_POOL_SIZE = 40;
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

	// 能力付与タイプ(金の凧)を倒した後の能力
	//  (残り時間の表示とパワーアップの演出は PowerUpEffect が行う)
	float m_abilityTimers[enAbility_Num] = {}; // 能力ごとの残り時間(0なら使えない)
	int   m_abilityOrder[enAbility_Num] = {};  // 能力ごとの、もらった順番(大きいほど新しい)
	AbilityType m_lastAbility = enAbility_None;// 最後にもらった能力
	int   m_abilityGrantCount = 0;             // 能力をもらった回数
	std::mt19937 m_rand{ std::random_device{}() };

	// 即着弾の光の線(散弾と重なると、1回に5本出る)
	struct Beam
	{
		SpriteRender glow;                     // 太くてうすい光(ぼかしの代わり)
		SpriteRender core;                     // 細くて明るい芯
		SpriteRender hit;                      // 当たった所の光
		Vector3 end;                           // 当たった所(ワールド座標)
		bool  isHitEnemy = false;              // 凧に当たったか
		bool  isVisible = false;               // 画面に出すか(カメラの後ろなら出さない)
	};
	Beam  m_beams[SHOTGUN_PELLET_NUM];
	int   m_beamNum = 0;                       // 今出している光の線の数
	float m_beamTimer = 0.0f;                  // 残り時間(0なら出さない)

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
	int   m_lastScore = 0;         // 前のフレームのポイント(変わったらポップアップを出す)
	bool  m_isScorePopupMinus = false; // ポップアップが減点か(減点は赤い「-30」)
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

