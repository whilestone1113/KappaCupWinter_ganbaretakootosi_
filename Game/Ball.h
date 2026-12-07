#pragma once

// 弾(羽根)
//  ラグ対策: モデルの読み込み(ModelRender::Init)は重いので、撃つたびに作らない。
//  ロード中に Create() で作っておき、Fire() で使い回す(オブジェクトプール)。
class Ball
{
public:
    // 最初に1回だけ呼ぶ(モデルと当たり判定を作る)
    void Create();

    // 撃つ。ads = trueならADS中の弾(速くて、あまり落ちない)
    void Fire(Vector3 position, Vector3 direction, bool ads);

    void Update();
    void Render(RenderContext& rc);

    // 飛んでいる弾を消す(試し打ちが終わった時に、残った弾が本番で当たらないように)
    void Cancel() { Park(); }

    // 撃ってからの時間(秒)。弾が足りない時に、一番古い弾を使い回すのに使う
    float GetFlyTime() const { return m_timer; }

    // 飛んでいない(使える)状態か
    bool IsDead() const
    {
        return m_isDead;
    }

    // 弾の動きの設定(予測線 TrajectoryLine も同じ値を使う)
    static constexpr float SPEED = 5200.0f;         // 発射速度(前は4500)
    static constexpr float GRAVITY = 980.0f;        // 重力
    static constexpr float ADS_SPEED = 7500.0f;     // ADS中の発射速度(前は6500)
    static constexpr float ADS_GRAVITY = 350.0f;    // ADS中の重力(小さいほどまっすぐ飛ぶ)
    static constexpr float LIFE_TIME = 2.0f;        // 消えるまでの時間(秒)
    static constexpr float HIT_RADIUS = 15.0f;      // 当たり判定の半径
    static constexpr float HIT_OFFSET_Y = 20.0f;    // 当たり判定の高さのずれ
    static constexpr float HIT_CHECK_STEP = 10.0f;  // 凧との当たり判定で、通り道を何cmごとに調べるか(すり抜け防止)
    static constexpr float SPAWN_DISTANCE = 100.0f; // カメラから何cm前に出すか
    static constexpr float DELTA_TIME = 1.0f / 60.0f;

    static float GetSpeed(bool ads) { return ads ? ADS_SPEED : SPEED; }

    // 1発で凧に与えるダメージ(「神の羽子板」の時はボスも一撃)。即着弾の能力も同じ値を使う
    static int GetDamage();
    static float GetGravity(bool ads) { return ads ? ADS_GRAVITY : GRAVITY; }

private:
    // 飛んでいる間の処理
    void UpdateFlying();

    // 使っていない弾を、ずっと下の見えない所に置いておく
    void Park();

    ModelRender m_modelRender;

    // 球の当たり判定
    PhysicsGhostObject m_physicsGhost;


    Vector3 m_position;
    Vector3 m_velocity;
    float m_gravity = GRAVITY;  // 重力

    float m_timer = 0.0f;
    bool m_isDead = true;       // 最初は使っていない状態

    Quaternion m_rotation;//球の見た目回転
    float m_spinAngle = 0.0f;    // 現在の回転角(度)
    float m_spinSpeed = 720.0f;  // 回転速度(度/秒)。大きいほど速く回る

    // 当たり判定の位置調整
    Vector3 m_hitBoxOffset = { 0.0f, HIT_OFFSET_Y, 0.0f };

    // モデルの位置調整
    Vector3 m_modelOffset = { 0.0f, 20.0f, 0.0f };
};
