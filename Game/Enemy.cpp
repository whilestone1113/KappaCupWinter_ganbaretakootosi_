#include "stdafx.h"
#include "Enemy.h"
#include <algorithm>
#include "sound/SoundSource.h"
#include "GameSettings.h"

std::vector<Enemy*> Enemy::s_enemyList;
bool Enemy::s_abilityFlag = false;
int Enemy::s_defeatedCount = 0;
int Enemy::s_defeatedCountByType[Enemy::enTypeNum] = {};
int Enemy::s_score = 0;
int Enemy::s_escapedCount = 0;
int Enemy::s_purpleEscapedCount = 0;
int Enemy::s_escapePenaltyTotal = 0;
int Enemy::s_purplePenaltyTotal = 0;
int Enemy::s_bonusTotal = 0;
float Enemy::s_difficulty = 0.0f;
std::vector<ModelRender*> Enemy::s_holePool;
std::vector<bool> Enemy::s_holeUsed;
bool Enemy::s_bossDefeated = false;

namespace
{
    // ---- 球が当たった所の穴(黒いしみ) ----
    //  モデルは SpriteGen/make_kite_hole.py で作る(紙の面(YZ)に、表と裏の2枚。半径1)
    const char* HOLE_MODEL_PATH = "Assets/tako_model/hole.tkm";
    const int   HOLE_POOL_NUM = 40;          // 穴のモデルの数(画面に出せる穴の数)
    const float HOLE_SIZE_MIN = 7.0f;        // 穴の大きさ(半径。凧を拡大する前。凧の紙は横100・縦135)
    const float HOLE_SIZE_MAX = 10.0f;
    // 穴を付けられる所(紙の上。凧を拡大する前のモデルの中の位置)
    const float HOLE_Y_MIN = 16.0f;
    const float HOLE_Y_MAX = 138.0f;
    const float HOLE_Z_MAX = 44.0f;

    // ---- ボスの設定 ----
    //  ボスの凧: 赤と白 + 筆文字の「龍」(形はタンクの凧と同じ)
    //    ※モデルと絵は SpriteGen/make_boss_kite.py で作る(boss.tkm / boss.DDS)
    const char* BOSS_MODEL_PATH = "Assets/tako_model/boss.tkm";
    //  「神業」のボスの凧: 金色 + 筆文字の「神」(形は同じ。これも make_boss_kite.py で作る)
    const char* GOD_BOSS_MODEL_PATH = "Assets/tako_model/boss_god.tkm";
    const float BOSS_SCALE = 4.0f;       // 大きさ
    const int   BOSS_HP = 40;            // HP(弾40発で倒せる)
    const int   HARD_BOSS_HP = 60;       // 「難しい」のボスのHP(ふだんより20多い)
    const float BOSS_RISE_SPEED = 250.0f;// 上がってくる速さ
    const int   POINT_BOSS = 3000;       // 倒した時のポイント

    // ---- 難易度(0.0 → 1.0)で、どれだけ変わるか ----
    const float DIFF_RISE_SPEED_UP = 0.6f;   // 上がる速さ: 最大で 1.6倍
    const float DIFF_HOVER_TIME_DOWN = 0.4f; // 浮かぶ時間: 最大で 0.6倍(早く逃げる)
    const float DIFF_MOVE_SPEED_UP = 0.8f;   // 動きの速さ: 最大で 1.8倍

    // ---- 「神業」の時だけ、さらに難しくする(凧の動きの4倍は GameSettings::GOD_KITE_SPEED_RATE) ----
    const int   GOD_TANK_HP = 5;             // タンクのHP(ふだんは3)
    const int   GOD_BOSS_HP = 100;           // ボスのHP(ふだんは40)
    const float GOD_SPEED_TYPE_RATE = 1.6f;  // スピードタイプは、さらにこの倍だけ速く動く
    const float GOD_RISE_RATE = 1.2f;        // 上がってくる速さを、さらにこの倍に
    const float GOD_HOVER_TIME_RATE = 0.6f;  // 浮かぶ時間(すぐ逃げる)

    // 倒した時のポイント(種類ごと)
    //  タンク: 3発必要なので高め / スピード: 動き回って当てにくいので少し高め
    const int POINT_NORMAL = 100;
    const int POINT_SPEED = 150;
    const int POINT_TANK = 200;
    const int POINT_SPECIAL = 100;   // 能力付与(倒すと連射・散弾・即着弾のどれかがもらえるので、ポイントは少なめ)

    // ---- 減点・おまけ ----
    //  ★変えたら SpriteGen/make_loading.py(ロード画面)と MapGen/gen_stage.py(屋台の得点表)も合わせる
    const int ESCAPE_PENALTY = 30;        // ふつうの凧を逃した時に、へる点
    const int PURPLE_PENALTY = 300;       // 紫の凧に当てた時に、へる点
    const int PURPLE_ESCAPE_BONUS = 100;  // 紫の凧が逃げきった時に、もらえる点

    // ---- 紫の凧(「神業」だけ) ----
    //  能力付与の凧と同じ形で、色だけ紫(SpriteGen/make_purple_kite.py で作る)
    const char* PURPLE_MODEL_PATH = "Assets/tako_model/purple.tkm";
}

int Enemy::GetEscapePenalty() { return ESCAPE_PENALTY; }
int Enemy::GetPurpleEscapeBonus() { return PURPLE_ESCAPE_BONUS; }

void Enemy::AddScore(int point)
{
    s_score += point;
    if (s_score < 0)
    {
        s_score = 0;
    }
}

void Enemy::OnEscaped()
{
    // 試し打ちの間は、点を変えない(試し打ちの記録は、本番の前に消える)
    if (GameSettings::IsPractice())
    {
        return;
    }
    if (m_type == enPurple)
    {
        // 紫の凧は、見逃せば得点がもらえる
        s_purpleEscapedCount++;
        s_bonusTotal += PURPLE_ESCAPE_BONUS;
        AddScore(PURPLE_ESCAPE_BONUS);
        return;
    }
    // ボスと、ボスの護衛だった凧(ボスを倒したあとに逃げる)は減点しない
    if (IsBoss() || m_wasGuard)
    {
        return;
    }
    s_escapedCount++;
    const int before = s_score;
    AddScore(-ESCAPE_PENALTY);
    s_escapePenaltyTotal += before - s_score;
}

int Enemy::GetPoint(EnemyType type)
{
    switch (type)
    {
    case enNormal:  return POINT_NORMAL;
    case enSpeed:   return POINT_SPEED;
    case enTank:    return POINT_TANK;
    case enSpecial: return POINT_SPECIAL;
    case enBoss:    return POINT_BOSS;
    case enPurple:  return -PURPLE_PENALTY;
    default:        return 0;
    }
}

const wchar_t* Enemy::GetTypeName(EnemyType type)
{
    switch (type)
    {
    case enNormal:  return L"ノーマル";
    case enSpeed:   return L"スピード";
    case enTank:    return L"タンク";
    case enSpecial: return L"能力付与";
    case enBoss:    return L"ボス";
    case enPurple:  return L"ペナルティ";
    default:        return L"";
    }
}

Enemy::Enemy()
{
    // 出ていない間もリストに入れておく(IsAlive() で出ているか分かる)
    s_enemyList.push_back(this);
}

Enemy::~Enemy()
{
    ReleaseHoles();

    // リストから自分を外す
    s_enemyList.erase(
        std::remove(s_enemyList.begin(), s_enemyList.end(), this),
        s_enemyList.end()
    );

    // 凧が全部消えたら(ゲームが終わったら)、穴のモデルも消す
    if (s_enemyList.empty())
    {
        for (ModelRender* hole : s_holePool)
        {
            delete hole;
        }
        s_holePool.clear();
        s_holeUsed.clear();
    }
}

bool Enemy::CreateHolePool(int numPerCall)
{
    for (int n = 0; n < numPerCall && (int)s_holePool.size() < HOLE_POOL_NUM; n++)
    {
        ModelRender* hole = new ModelRender;
        hole->SetRaytracingWorld(false);
        hole->SetShadowCasterFlag(false);   // 小さいので影は落とさない
        hole->Init(HOLE_MODEL_PATH);
        s_holePool.push_back(hole);
        s_holeUsed.push_back(false);
    }
    return (int)s_holePool.size() >= HOLE_POOL_NUM;
}

void Enemy::AddHole(const Vector3& worldPos)
{
    if (m_isActive == false || m_holeNum >= MAX_HOLES)
    {
        return;
    }
    // あいている穴のモデルをさがす(全部使っていたら、穴は付けない)
    int index = -1;
    for (int i = 0; i < (int)s_holeUsed.size(); i++)
    {
        if (s_holeUsed[i] == false) { index = i; break; }
    }
    if (index < 0)
    {
        return;
    }

    // 当たった所を、凧のモデルの中の位置に直す(IsHit と同じ3本の軸を使う)
    Vector3 ay(0.0f, 1.0f, 0.0f);
    Vector3 az(0.0f, 0.0f, 1.0f);
    m_rotation.Apply(ay);
    m_rotation.Apply(az);
    Vector3 diff = worldPos - m_position;
    float ly = diff.Dot(ay) / m_scale;
    float lz = diff.Dot(az) / m_scale;
    ly = fmaxf(HOLE_Y_MIN, fminf(ly, HOLE_Y_MAX));
    lz = fmaxf(-HOLE_Z_MAX, fminf(lz, HOLE_Z_MAX));

    // 大きさと向きは、少しずつばらばらにする
    const float r0 = (float)(rand() % 1000) / 1000.0f;
    const float r1 = (float)(rand() % 1000) / 1000.0f;

    Hole& hole = m_holes[m_holeNum++];
    hole.poolIndex = index;
    hole.local = Vector3(0.0f, ly, lz);   // 紙の面(x = 0)の上。モデルが表と裏に1枚ずつある
    hole.roll = r0 * 6.2832f;
    hole.size = HOLE_SIZE_MIN + (HOLE_SIZE_MAX - HOLE_SIZE_MIN) * r1;
    s_holeUsed[index] = true;
    UpdateHoles();
}

void Enemy::UpdateHoles()
{
    for (int i = 0; i < m_holeNum; i++)
    {
        const Hole& hole = m_holes[i];
        if (hole.poolIndex >= (int)s_holePool.size())
        {
            continue;
        }
        Vector3 offset = hole.local * m_scale;
        m_rotation.Apply(offset);

        // 紙の面と直角の向き(X)のまわりに回してから、凧と同じ向きにする
        Quaternion rot;
        rot.SetRotation(Vector3::AxisX, hole.roll);
        rot.Multiply(m_rotation);

        const float size = hole.size * m_scale;
        ModelRender* model = s_holePool[hole.poolIndex];
        model->SetPosition(m_position + offset);
        model->SetRotation(rot);
        model->SetScale(Vector3(size, size, size));
        model->Update();
    }
}

void Enemy::ReleaseHoles()
{
    for (int i = 0; i < m_holeNum; i++)
    {
        const int index = m_holes[i].poolIndex;
        if (index < (int)s_holeUsed.size())
        {
            s_holeUsed[index] = false;
        }
    }
    m_holeNum = 0;
}

void Enemy::SetEnemyType(EnemyType type)
{
    m_type = type;

    float scale = 1.0f;
    // 凧のモデル(tako_model/*.tkm)の紙の部分は、高さ 9.6〜144.7、横はば ±50.4
    //  (前は 中心65・縦±65・横±60 で、見た目より 12cm 下にずれていて、横は 10cm 広かった)
    Vector3 half(5.0f, 68.0f, 51.0f);   // 黄色い部分の大きさの半分(横, 縦, 厚み) ※拡大前
    Vector3 offset(0.0f, 77.0f, 0.0f);    // 黄色い部分の中心のずれ(拡大前)

    switch (m_type)
    {
    case enNormal:
        m_hp = 1;
        m_hitRadius = 180.0f;
        scale = 1.0f;
        m_riseSpeed = 150.0f;   // (前は220。狙いやすいように遅くした)
        break;
    case enSpeed:
        m_hp = 1;
        m_hitRadius = 180.0f;
        scale = 0.8f;
        m_riseSpeed = 180.0f;   // 少し速く上がってくる(前は320 → 220 → 180)
        break;
    case enTank:
        m_hp = 3;
        m_hitRadius = 260.0f;
        scale = 1.8f;
        m_riseSpeed = 100.0f;   // 重いのでゆっくり(前は140)
        break;
    case enSpecial:
        m_hp = 1;
        m_hitRadius = 180.0f;
        scale = 1.2f;
        m_riseSpeed = 180.0f;   // (前は260)
        break;
    case enBoss:
        m_hp = BOSS_HP;
        m_hitRadius = 400.0f;
        scale = BOSS_SCALE;
        m_riseSpeed = BOSS_RISE_SPEED;
        break;
    case enPurple:
        m_hp = 1;
        m_hitRadius = 180.0f;
        scale = 1.2f;
        m_riseSpeed = 170.0f;
        break;
    default:
        break;
    }
    // 「難しい」では、ボスがかたくなる
    if (m_type == enBoss && GameSettings::GetDifficulty() == GameSettings::enDifficultyHard)
    {
        m_hp = HARD_BOSS_HP;
    }
    // 「神業」では、タンクとボスがかたくなる
    if (GameSettings::IsGod())
    {
        if (m_type == enTank) { m_hp = GOD_TANK_HP; }
        if (m_type == enBoss) { m_hp = GOD_BOSS_HP; }
    }
    m_maxHp = m_hp;
    m_scale = scale;

    // 拡大した分だけ、当たり判定も大きくする
    m_bodyHalf = Vector3(half.x * scale, half.y * scale, half.z * scale);
    m_bodyOffset = Vector3(offset.x * scale, offset.y * scale, offset.z * scale);
    // 当たり判定の箱がすっぽり入る球の半径(凧の位置が中心。IsHit で先にふるい落とすのに使う)
    m_boundRadius = m_bodyOffset.Length() + m_bodyHalf.Length();
}

bool Enemy::Start()
{
    // 重いモデルの読み込みは、ここで1回だけ(ロード中に行われる)
    //  レイトレーシングは使っていないので、レイトレの世界には登録しない(読み込みと片付けを軽くする)
    m_modelRender.SetRaytracingWorld(false);
    switch (m_type)
    {
    case enNormal:  m_modelRender.Init("Assets/tako_model/norml.tkm"); break;
    case enSpeed:   m_modelRender.Init("Assets/tako_model/speed.tkm"); break;
    case enTank:    m_modelRender.Init("Assets/tako_model/tank.tkm");  break;
    case enSpecial: m_modelRender.Init("Assets/tako_model/gold.tkm");  break;
    case enBoss:    m_modelRender.Init(GameSettings::IsGod() ? GOD_BOSS_MODEL_PATH : BOSS_MODEL_PATH); break;
    case enPurple:  m_modelRender.Init(PURPLE_MODEL_PATH); break;
    default: break;
    }
    m_modelRender.SetScale(Vector3(m_scale, m_scale, m_scale));
    m_modelRender.SetPosition(m_position);
    m_modelRender.SetRotation(m_rotation);
    m_modelRender.Update();

    return true;
}

void Enemy::Activate(const Vector3& position, float riseTargetY, const Vector3& faceTarget)
{
    // 崖下(谷)から湧くので、高さの制限はなし
    m_position = position;
    m_velocity = Vector3::Zero;
    m_basePosition = position;
    m_riseTargetY = riseTargetY;
    FaceTo(faceTarget);
    m_rotation.SetRotationY(m_facingYawRad);

    // 状態を最初に戻す
    ReleaseHoles();
    m_isActive = true;
    m_isGuard = false;   // 護衛にする時は、この後で SetGuard(true)
    m_wasGuard = false;
    m_state = enAlive;
    m_phase = enRising;
    m_hp = m_maxHp;
    m_timer = 0.0f;
    m_hoverTimer = 0.0f;
    m_fallSpeed = 0.0f;
    m_fallTimer = 0.0f;
    m_spinAngle = 0.0f;

    // モデルの位置もすぐ合わせる(スタート待ちの間は Update が動かないので、
    //  合わせないと、ロード中に作った時の位置(広場のまん中)に凧が見えてしまう)
    if (IsStart())
    {
        m_modelRender.SetPosition(m_position);
        m_modelRender.SetRotation(m_rotation);
        m_modelRender.Update();
    }

    // 今の難易度で、速さや浮かぶ時間を決める(ボスは難易度で変えない)
    float level = IsBoss() ? 0.0f : s_difficulty;
    // タイトルで「難しい」をえらんだ時は、動き(上がる・ゆれる・逃げる速さ)が2倍、「神業」は4倍。ボスも速くなる
    m_kiteSpeedRate = GameSettings::GetKiteSpeedRate();
    m_curRiseSpeed = m_riseSpeed * (1.0f + DIFF_RISE_SPEED_UP * level) * m_kiteSpeedRate;
    m_hoverTime = HOVER_TIME * (1.0f - DIFF_HOVER_TIME_DOWN * level);
    m_moveSpeedScale = (1.0f + DIFF_MOVE_SPEED_UP * level) * m_kiteSpeedRate;

    // 「神業」: もっと速く上がってきて、すぐ逃げる。スピードタイプはさらに速く動く
    if (GameSettings::IsGod() && IsBoss() == false)
    {
        m_curRiseSpeed *= GOD_RISE_RATE;
        m_hoverTime *= GOD_HOVER_TIME_RATE;
        if (m_type == enSpeed)
        {
            m_moveSpeedScale *= GOD_SPEED_TYPE_RATE;
        }
    }
}

void Enemy::Deactivate()
{
    m_isActive = false;
    ReleaseHoles();
}

void Enemy::Damage(int damage)
{
    // 落下中は何もしない
    if (m_state != enAlive)
    {
        return;
    }

    // 当たった音を鳴らす
    SoundSource* se = NewGO<SoundSource>(0);
    se->Init(10);          // 登録した番号
    se->SetVolume(GameSettings::GetSeVolume());   // 音量(0.0〜1.0)。設定画面の「効果音量」
    se->Play(false);       // false = 1回だけ鳴らす


    m_hp -= damage;


    if (m_hp <= 0)
    {
        m_hp = 0;
        m_state = enFalling;

        // 種類ごとの数
        s_defeatedCountByType[m_type]++;

        if (m_type == enPurple)
        {
            // 紫の凧に当ててしまった: 減点(撃破数には入れない)
            const int before = s_score;
            AddScore(GetPoint(m_type));
            s_purplePenaltyTotal += before - s_score;
            return;
        }

        s_defeatedCount++;//撃破数を＋する

        // ポイントを足す
        AddScore(GetPoint(m_type));

        // 能力付与タイプを倒したらフラグを立てる
        if (m_type == enSpecial)
        {
            s_abilityFlag = true;
        }

        if (IsBoss())
        {
            s_bossDefeated = true;
        }
    }
}

void Enemy::Update()
{
    // 出ていない凧は何もしない。設定画面が開いている間と、スタート待ちの間も止める
    if (m_isActive == false || GameSettings::IsGameStopped())
    {
        return;
    }

    const float deltaTime = 1.0f / 60.0f;

    m_timer += deltaTime;

    if (m_state == enAlive)
    {
        // 段階ごとに、動きの中心(m_basePosition)の高さを変える
        switch (m_phase)
        {
        case enRising:
            // 崖下から上がってくる
            m_basePosition.y += m_curRiseSpeed * deltaTime;
            if (m_basePosition.y >= m_riseTargetY)
            {
                m_basePosition.y = m_riseTargetY;
                m_phase = enHovering;
            }
            break;

        case enHovering:
            // しばらく浮かんだら逃げる(ボスと、ボスの護衛は逃げない)
            m_hoverTimer += deltaTime;
            if (IsBoss() == false && m_isGuard == false && m_hoverTimer >= m_hoverTime)
            {
                m_phase = enEscaping;
            }
            break;

        case enEscaping:
            // 上に逃げていく(逃げている途中も撃ち落とせる)
            m_basePosition.y += ESCAPE_SPEED * m_kiteSpeedRate * deltaTime;
            if (m_basePosition.y >= ESCAPE_Y)
            {
                OnEscaped();   // 逃げきった(ふつうの凧は減点、紫の凧はおまけ)
                Deactivate();
                return;
            }
            break;
        }

        const Vector3 prevPosition = m_position;
        Move();
        m_velocity = (m_position - prevPosition) * (1.0f / deltaTime);
    }
    else
    {
        Fall(deltaTime);

        // 落下が終わったら、しまう(消さずに次に使い回す)
        if (m_fallTimer >= 3.0f)
        {
            Deactivate();
            return;
        }
    }




    m_modelRender.SetPosition(m_position);
    m_modelRender.SetRotation(m_rotation);
    m_modelRender.Update();

    UpdateHoles();
}

void Enemy::Move()
{
    m_position = m_basePosition;

    // FaceToで決めた向きに凧を向ける
    m_rotation.SetRotationY(m_facingYawRad);

    // 難易度が上がるほど、動きが速くなる
    const float t = m_timer * m_moveSpeedScale;

    switch (m_type)
    {
    case enNormal:
        // ゆっくり上下にふわふわ
        m_position.y += sinf(t * 2.0f) * 30.0f;
        break;

    case enSpeed:
    {
        // 凧から見て左右に行ったり来たり(凧の横方向 = ローカルのZ方向)
        Vector3 side(0.0f, 0.0f, 1.0f);
        m_rotation.Apply(side);
        //  (速さ1.2・幅400 → 0.8・300 → 0.6・250。狙いやすいように、ゆっくり・せまくした)
        //  一番速い時の横の速さ = 0.6 × 250 = 150cm/秒(難易度が最大の時は 1.8倍)
        m_position += side * (sinf(t * 0.6f) * 250.0f);
        break;
    }

    case enBoss:
    {
        // 大きく左右に動きながら、ゆっくり上下する
        // (浮かび始めてから動き出すので、上がってくる間は左右に動かない)
        if (m_phase != enRising)
        {
            Vector3 side(0.0f, 0.0f, 1.0f);
            m_rotation.Apply(side);
            m_position += side * (sinf(m_hoverTimer * 0.5f * m_moveSpeedScale) * 700.0f);
        }
        m_position.y += sinf(m_timer * 1.2f * m_moveSpeedScale) * 60.0f;
        break;
    }

    case enTank:
        // 重そうにゆっくり上下
        m_position.y += sinf(t * 1.0f) * 20.0f;
        break;

    case enSpecial:
        // 上下にふわふわ(回転はやめた)
        m_position.y += sinf(t * 2.0f) * 40.0f;
        break;

    case enPurple:
    {
        // ゆっくり左右にただよって、ほかの凧の前を横切る(じゃまをする)
        Vector3 side(0.0f, 0.0f, 1.0f);
        m_rotation.Apply(side);
        m_position += side * (sinf(t * 0.35f) * 350.0f);
        m_position.y += sinf(t * 1.6f) * 35.0f;
        break;
    }

    default:
        break;
    }

    // (崖下から上がってくるので、高さの下限はなし)
}

void Enemy::Fall(float deltaTime)
{
    // 落ちるほど速くなる
    m_fallSpeed += 980.0f * deltaTime;
    m_position.y -= m_fallSpeed * deltaTime;

    // 回転しながら落ちる
    m_spinAngle += 360.0f * deltaTime;
    // 先にスピン、その後に凧の向き(FaceTo)へ向ける
    Quaternion spinRot;
    spinRot.SetRotationDegZ(m_spinAngle);
    Quaternion yawRot;
    yawRot.SetRotationY(m_facingYawRad);
    m_rotation = spinRot;
    m_rotation.Multiply(yawRot);

    m_fallTimer += deltaTime;
}



void Enemy::Render(RenderContext& rc)
{
    if (m_isActive == false)
    {
        return;
    }
    m_modelRender.Draw(rc);

    for (int i = 0; i < m_holeNum; i++)
    {
        if (m_holes[i].poolIndex < (int)s_holePool.size())
        {
            s_holePool[m_holes[i].poolIndex]->Draw(rc);
        }
    }
}


bool Enemy::IsHit(const Vector3& point, float radius) const
{
    // まず、凧のまわりの大きな球より遠ければ、当たらない(軽い計算で先にふるい落とす)
    //  (予測線が1フレームに何千回も呼ぶので、細かい計算は近い時だけにする)
    {
        Vector3 toPoint = point - m_position;
        float bound = m_boundRadius + radius;
        if (toPoint.LengthSq() > bound * bound)
        {
            return false;
        }
    }

    // 凧の向きに合わせた3本の軸
    Vector3 ax(1.0f, 0.0f, 0.0f);
    Vector3 ay(0.0f, 1.0f, 0.0f);
    Vector3 az(0.0f, 0.0f, 1.0f);
    m_rotation.Apply(ax);
    m_rotation.Apply(ay);
    m_rotation.Apply(az);

    // 黄色い部分の中心
    Vector3 off = m_bodyOffset;
    m_rotation.Apply(off);
    Vector3 center = m_position + off;

    // 弾の位置を、凧から見た座標に直す
    Vector3 diff = point - center;
    float lx = diff.Dot(ax);
    float ly = diff.Dot(ay);
    float lz = diff.Dot(az);

    // 箱の中で一番近い点(minやmaxのマクロ対策で fminf と fmaxf を使う)
    float cx = fmaxf(-m_bodyHalf.x, fminf(lx, m_bodyHalf.x));
    float cy = fmaxf(-m_bodyHalf.y, fminf(ly, m_bodyHalf.y));
    float cz = fmaxf(-m_bodyHalf.z, fminf(lz, m_bodyHalf.z));

    float dx = lx - cx;
    float dy = ly - cy;
    float dz = lz - cz;
    return (dx * dx + dy * dy + dz * dz) <= radius * radius;
}

float Enemy::GetCrossLineRate(const Vector3& start, const Vector3& end) const
{
    // まず、線が凧のまわりの大きな球から遠ければ、通らない(軽い計算で先にふるい落とす)
    {
        Vector3 line = end - start;
        Vector3 toCenter = m_position - start;
        float lenSq = line.LengthSq();
        float t = (lenSq > 0.0001f) ? toCenter.Dot(line) / lenSq : 0.0f;
        t = fmaxf(0.0f, fminf(t, 1.0f));
        Vector3 nearest = start + line * t;   // 線の上で、凧に一番近い点
        Vector3 diff = m_position - nearest;
        if (diff.LengthSq() > m_boundRadius * m_boundRadius)
        {
            return -1.0f;
        }
    }

    // 凧の向きに合わせた3本の軸(IsHit と同じ)
    Vector3 axis[3] = {
        Vector3(1.0f, 0.0f, 0.0f),
        Vector3(0.0f, 1.0f, 0.0f),
        Vector3(0.0f, 0.0f, 1.0f),
    };
    for (Vector3& a : axis)
    {
        m_rotation.Apply(a);
    }

    // 黄色い部分の中心
    Vector3 off = m_bodyOffset;
    m_rotation.Apply(off);
    Vector3 center = m_position + off;

    // 線の始まりと向きを、凧から見た座標に直す
    Vector3 diff = start - center;
    Vector3 dir = end - start;
    const float half[3] = { m_bodyHalf.x, m_bodyHalf.y, m_bodyHalf.z };

    // 線の上の位置を t(0.0 = start、1.0 = end)で表して、
    // 箱の中に入っている t の範囲を、軸ごとにせばめていく
    float tMin = 0.0f;
    float tMax = 1.0f;
    for (int i = 0; i < 3; i++)
    {
        float s = diff.Dot(axis[i]);
        float d = dir.Dot(axis[i]);
        if (fabsf(d) < 0.0001f)
        {
            // この軸の向きには動かない。箱の外なら通らない
            if (fabsf(s) > half[i])
            {
                return -1.0f;
            }
            continue;
        }
        float t1 = (-half[i] - s) / d;
        float t2 = (half[i] - s) / d;
        if (t1 > t2)
        {
            float tmp = t1; t1 = t2; t2 = tmp;
        }
        tMin = fmaxf(tMin, t1);
        tMax = fminf(tMax, t2);
        if (tMin > tMax)
        {
            return -1.0f;
        }
    }
    // 箱に入る所(線の始まりが箱の中なら 0.0)
    return tMin;
}

// 撃破数を取得
int Enemy::GetDefeatedCount()
{
    return s_defeatedCount;
}

// 撃破数をリセット
void Enemy::ResetDefeatedCount()
{
    s_defeatedCount = 0;
    s_score = 0;
    s_escapedCount = 0;
    s_purpleEscapedCount = 0;
    s_escapePenaltyTotal = 0;
    s_purplePenaltyTotal = 0;
    s_bonusTotal = 0;
    s_bossDefeated = false;
    s_difficulty = 0.0f;
    for (int& count : s_defeatedCountByType)
    {
        count = 0;
    }
}