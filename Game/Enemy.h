#pragma once

#include "k2EnginePreCompile.h"
#include <vector>


class Enemy : public IGameObject
{
public:
    // エネミーの種類
    enum EnemyType
    {
        enNormal,   // ノーマル(HP1、その場でふわふわ)
        enSpeed,    // スピード(HP1、左右に往復)
        enTank,     // タンク(HP3、HPバー付き)
        enSpecial,  // 能力付与(倒すとフラグが立つ)
        enBoss,     // ボス(最後に1体だけ出てくる。HPが多く、逃げない)
        enPurple,   // ペナルティタイプ(紫の凧。「神業」だけ。当てると減点、逃げきると得点がもらえる)
        enTypeNum   // 種類の数(配列の大きさに使う)
    };

    // ふつうの凧の種類の数(ボスと紫の凧は入らない)
    static constexpr int NORMAL_TYPE_NUM = 4;

    Enemy();
    ~Enemy();

    bool Start();
    void Update();
    void Render(RenderContext& rc);
    

    // NewGOの直後に1回だけ呼ぶ(種類ごとのHPや大きさもここで決まる)
    void SetEnemyType(EnemyType type);
    EnemyType GetEnemyType() const { return m_type; }

    // ---- 使い回し(オブジェクトプール) ----
    //  ラグ対策: 凧はロード中にまとめて作っておき、出す時は Activate で使い回す。
    //  (NewGO/DeleteGO のたびにモデルを読み込む・消すと重いため)
    //  position = 出てくる位置, riseTargetY = ここまで上がってきて浮かぶ, faceTarget = この位置のほうを向く
    void Activate(const Vector3& position, float riseTargetY, const Vector3& faceTarget);
    bool IsActive() const { return m_isActive; }
    // しまう(次に使い回せる状態にする)。試し打ちの後に、凧を最初の状態に戻す時にも使う
    void Deactivate();

    // 指定した位置のほうを向く(水平方向)
    void FaceTo(const Vector3& target)
    {
        float dx = target.x - m_position.x;
        float dz = target.z - m_position.z;
        if (fabsf(dx) < 0.001f && fabsf(dz) < 0.001f)
        {
            return;
        }
        m_facingYawRad = atan2f(-dz, dx);
    }

    const Vector3& GetPosition() const { return m_position; }
    // 黄色い部分(当たり判定の箱)のまん中と、縦の大きさの半分。動いている速さ(cm/秒)
    //  (コントローラーのエイムアシスト(GameCamera)が使う)
    Vector3 GetBodyCenter() const { return m_position + m_bodyOffset; }
    float GetBodyHalfHeight() const { return m_bodyHalf.y; }
    const Vector3& GetVelocity() const { return m_velocity; }
    float GetHitRadius() const { return m_hitRadius; }
    bool IsHit(const Vector3& point, float radius) const;   
    // start → end の線が、黄色い部分(薄い箱)を通るか(予測線が凧の後ろに隠れるかを調べる)
    bool IsCrossLine(const Vector3& start, const Vector3& end) const
    {
        return GetCrossLineRate(start, end) >= 0.0f;
    }
    // start → end の線が、黄色い部分(薄い箱)に入る所を 0.0(start)〜1.0(end) で返す。通らなければ -1.0
    //  (即着弾の能力で、一番手前の凧を探すのに使う)
    float GetCrossLineRate(const Vector3& start, const Vector3& end) const;
    bool IsAlive() const { return m_isActive && m_state == enAlive; }

    // ダメージを受ける
    void Damage(int damage);

    // ---- 球が当たった所の穴(黒いしみ) ----
    //  worldPos = 当たった所(ゲームの座標)。Damage の前に呼ぶ
    void AddHole(const Vector3& worldPos);
    //  穴のモデルを、ロード中に何個かずつ作っておく(全部できたら true)。Game が呼ぶ
    //  (凧が全部消えた時に、いっしょに消える)
    static bool CreateHolePool(int numPerCall);

    // 全エネミーのリスト(弾の当たり判定で使う)
    static std::vector<Enemy*>& GetList() { return s_enemyList; }

    // 能力付与タイプを倒したらtrueになるフラグ(Player が見て、連射・散弾・即着弾のどれかをもらう)
    static bool HasAbilityFlag() { return s_abilityFlag; }
    static void ResetAbilityFlag() { s_abilityFlag = false; }


    // 倒したエネミーの数を取得
    static int GetDefeatedCount();

    // 撃破数をリセット(ポイント、種類ごとの数、ボスの記録も消す)
    static void ResetDefeatedCount();

    // 種類ごとの撃破数
    static int GetDefeatedCount(EnemyType type) { return s_defeatedCountByType[type]; }

    // 合計ポイント(減点のあと。0より下にはならない)
    static int GetScore() { return s_score; }

    // ---- 減点・おまけ ----
    //  ・ふつうの凧を逃す(上に逃げきられる)と ESCAPE_PENALTY 点へる
    //  ・紫の凧に当てると PURPLE_PENALTY 点へる。紫の凧が逃げきると PURPLE_ESCAPE_BONUS 点もらえる
    static int GetEscapedCount() { return s_escapedCount; }          // 逃した凧の数(紫の凧とボスの護衛は入らない)
    static int GetPurpleEscapedCount() { return s_purpleEscapedCount; } // 逃げきった紫の凧の数
    static int GetEscapePenaltyTotal() { return s_escapePenaltyTotal; } // 凧を逃して、本当にへった点(0より下にならなかった分)
    static int GetPurplePenaltyTotal() { return s_purplePenaltyTotal; } // 紫の凧に当てて、本当にへった点
    static int GetBonusTotal() { return s_bonusTotal; }              // 紫の凧を見逃してもらった点の合計
    static int GetEscapePenalty();
    static int GetPurpleEscapeBonus();
    bool IsPurple() const { return m_type == enPurple; }

    // 倒した時のポイントと、種類の名前
    static int GetPoint(EnemyType type);
    static const wchar_t* GetTypeName(EnemyType type);

    // ---- 難易度 ----
    //  0.0 = 一番やさしい(始まった時) 〜 1.0 = 一番むずかしい(ボスが出る時)
    //  Activate した時の値で、上がる速さ・浮かぶ時間・動きの速さが決まる
    static void SetDifficulty(float level) { s_difficulty = level; }
    static float GetDifficulty() { return s_difficulty; }

    // ---- ボスの護衛(ボスの前に出て、邪魔をする凧) ----
    //  Activate の後に SetGuard(true) にする。護衛の間は逃げない
    //  StopGuard() で護衛をやめると、もう浮かぶ時間が過ぎているので、すぐ上に逃げていく
    void SetGuard(bool isGuard) { m_isGuard = isGuard; if (isGuard) { m_wasGuard = true; } }
    void StopGuard() { m_isGuard = false; }
    bool IsGuard() const { return m_isGuard; }

    // ---- ボス ----
    bool IsBoss() const { return m_type == enBoss; }
    int GetHp() const { return m_hp; }
    int GetMaxHp() const { return m_maxHp; }
    static bool IsBossDefeated() { return s_bossDefeated; }

private:
    enum EnemyState
    {
        enAlive,    // 飛んでいる
        enFalling   // 撃たれて落ちている
    };

    // 飛んでいる間の段階
    enum FlyPhase
    {
        enRising,   // 崖下から上がってくる
        enHovering, // 決まった高さでふわふわ
        enEscaping  // 上に逃げていく
    };

    void Move();               // 生きている間の動き
    void Fall(float deltaTime); // 落下
    void OnEscaped();           // 上に逃げきった時(減点・おまけ)
    static void AddScore(int point); // 点を足す(マイナスもある。0より下にはしない)
  

private:
    void UpdateHoles();         // 穴を凧の動きに合わせる
    void ReleaseHoles();        // 穴を外す(しまう時)

    ModelRender m_modelRender;
    FontRender  m_hpFont;       // HPバー(文字で表示)

    // 球が当たった所の穴(凧から見た位置。穴のモデルはみんなで使い回す)
    struct Hole
    {
        int     poolIndex;      // 使っている穴のモデルの番号
        Vector3 local;          // 凧のモデルの中の位置(拡大する前)
        float   roll;           // 向き(穴の形が同じに見えないよう、回しておく)
        float   size;           // 大きさ(拡大する前)
    };
    static constexpr int MAX_HOLES = 10;     // 1体に付く穴の数の上限
    Hole m_holes[MAX_HOLES];
    int  m_holeNum = 0;
    static std::vector<ModelRender*> s_holePool;   // 穴のモデル
    static std::vector<bool>         s_holeUsed;   // 使っているか


   

    EnemyType  m_type = enNormal;
    EnemyState m_state = enAlive;
    bool       m_isActive = false;   // 出ているか(falseの間は動かず、表示もしない)
    bool       m_isGuard = false;    // ボスの護衛か
    bool       m_wasGuard = false;   // 今回、護衛をしていたか(護衛をやめて逃げても減点しない)
    float      m_scale = 1.0f;

    Vector3 m_position;
    Vector3 m_velocity = Vector3::Zero;   // 動いている速さ(cm/秒)
    Vector3 m_basePosition;     // 動きの中心位置
    Quaternion m_rotation;

    int   m_hp = 1;
    int   m_maxHp = 1;
    float m_hitRadius = 80.0f;  // 弾との当たり判定の大きさ
    Vector3 m_bodyOffset = Vector3::Zero;   // 黄色い部分の中心(凧の原点からのずれ)
    Vector3 m_bodyHalf = Vector3::Zero;   // 黄色い部分の大きさの半分(横, 縦, 厚み)
    float   m_boundRadius = 100000.0f;    // 黄色い部分がすっぽり入る球の半径(IsHit を軽くするため。種類を決めた時に計算)
    float m_timer = 0.0f;
    
    // 落下用
    float m_fallSpeed = 0.0f;
    float m_fallTimer = 0.0f;
    float m_spinAngle = 0.0f;

    // 上がってくる動き用
    FlyPhase m_phase = enRising;
    float m_riseTargetY = 200.0f;  // ここまで上がる
    float m_riseSpeed = 200.0f;    // 上がる速さ(cm/秒)。種類ごとの基本の値
    float m_curRiseSpeed = 200.0f; // 今回の上がる速さ(難易度をかけた値)
    float m_hoverTime = 12.0f;     // 今回の浮かぶ時間(難易度で短くなる)
    float m_moveSpeedScale = 1.0f; // 今回の動きの速さの倍率(難易度で速くなる)
    float m_kiteSpeedRate = 1.0f;  // タイトルでえらんだ難易度の倍率(難しい = 2.0)
    float m_hoverTimer = 0.0f;     // 浮かんでいる時間
    static constexpr float HOVER_TIME = 12.0f;     // この秒数浮かんだら逃げる
    static constexpr float ESCAPE_SPEED = 300.0f;  // 逃げる速さ
    static constexpr float ESCAPE_Y = 3000.0f;     // ここまで逃げたら消える

    static std::vector<Enemy*> s_enemyList;
    static bool s_abilityFlag;

    // 倒したエネミーの数
    static int s_defeatedCount;
    static int s_defeatedCountByType[enTypeNum];   // 種類ごとの撃破数
    static int s_score;                            // 合計ポイント
    static int s_escapedCount;                     // 逃した凧の数
    static int s_purpleEscapedCount;               // 逃げきった紫の凧の数
    static int s_escapePenaltyTotal;               // 凧を逃して、へった点の合計
    static int s_purplePenaltyTotal;               // 紫の凧に当てて、へった点の合計
    static int s_bonusTotal;                       // 紫の凧を見逃してもらった点の合計

    static float s_difficulty;    // 難易度(0.0〜1.0)
    static bool  s_bossDefeated;  // ボスを倒したか

    float m_facingYawRad = 3.14159265f; // 向き(初期は今までと同じY軸180度)
};