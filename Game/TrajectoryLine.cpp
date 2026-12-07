#include "stdafx.h"
#include "TrajectoryLine.h"
#include "Enemy.h"
#include "Player.h"
#include "GameSettings.h"
#include "BulletCollision/CollisionDispatch/btGhostObject.h"

namespace
{
    const char* DOT_TEXTURE = "Assets/sprite/trajectoryDot.DDS";

    const float DOT_SIZE = 14.0f;         // 点の大きさ(ピクセル)
    const float END_MARK_SIZE = 36.0f;    // 着弾マークの大きさ(ピクセル)

    // 遠くの点ほど小さくする(この距離で等倍)
    const float SCALE_BASE_DISTANCE = 400.0f;
    const float SCALE_MIN = 0.35f;
    const float SCALE_MAX = 1.5f;

    // 色(R, G, B, 透明度)
    const Vector4 COLOR_NORMAL(1.0f, 1.0f, 1.0f, 0.75f);   // ふつう: 白
    const Vector4 COLOR_HIT_ENEMY(1.0f, 0.25f, 0.2f, 0.9f); // 凧に当たる: 赤
    const Vector4 COLOR_BEHIND(0.45f, 0.45f, 0.45f, 0.55f);  // 凧の後ろに隠れている所: 灰色
    const Vector4 COLOR_HITSCAN(0.55f, 0.95f, 1.0f, 0.8f);   // 即着弾の能力の時: 水色(まっすぐな線)
    const float   HITSCAN_MARK_SCALE = 1.2f;                 // 即着弾の時の、当たる所の印の大きさ
    const Vector4 COLOR_SPREAD(1.0f, 0.55f, 0.3f, 0.85f);    // 散弾の広がりの印: だいだい色
    const float   SPREAD_MARK_SIZE = 12.0f;                  // 散弾の広がりの印の大きさ(ピクセル)
    const float   SPREAD_MARK_DISTANCE = 1000.0f;            // 印を置く遠さ(向きだけ分かればいい)

    // カメラから見て、pos が凧の後ろに隠れているか
    //  (カメラから pos までの線が、どれかの凧を通っていたら隠れている)
    bool IsBehindEnemy(const Vector3& pos)
    {
        const Vector3& cameraPos = g_camera3D->GetPosition();
        for (Enemy* enemy : Enemy::GetList())
        {
            if (enemy->IsAlive() && enemy->IsCrossLine(cameraPos, pos))
            {
                return true;
            }
        }
        return false;
    }

    // 弾がすり抜ける物(弾の当たり判定・プレイヤー)を無視するレイ判定
    struct TrajectoryRayCallback : public btCollisionWorld::ClosestRayResultCallback
    {
        TrajectoryRayCallback(const btVector3& from, const btVector3& to)
            : btCollisionWorld::ClosestRayResultCallback(from, to)
        {
        }

        bool needsCollision(btBroadphaseProxy* proxy) const override
        {
            const btCollisionObject* obj =
                static_cast<const btCollisionObject*>(proxy->m_clientObject);

            // 飛んでいる弾(ゴースト)には当てない
            if (btGhostObject::upcast(obj) != nullptr)
            {
                return false;
            }
            // プレイヤー(キャラクターコントローラー)には当てない
            if (obj->getCollisionFlags() & btCollisionObject::CF_CHARACTER_OBJECT)
            {
                return false;
            }
            return btCollisionWorld::ClosestRayResultCallback::needsCollision(proxy);
        }
    };
}

bool TrajectoryLine::RayTestStage(const Vector3& start, const Vector3& end, Vector3& hitPos)
{
    btVector3 from(start.x, start.y, start.z);
    btVector3 to(end.x, end.y, end.z);

    TrajectoryRayCallback callback(from, to);
    PhysicsWorld::GetInstance()->GetDynamicWorld()->rayTest(from, to, callback);

    if (callback.hasHit() == false)
    {
        return false;
    }
    hitPos.Set(
        callback.m_hitPointWorld.x(),
        callback.m_hitPointWorld.y(),
        callback.m_hitPointWorld.z()
    );
    return true;
}

TrajectoryLine::TrajectoryLine()
{
    for (auto& dot : m_dots)
    {
        dot.Init(DOT_TEXTURE, DOT_SIZE, DOT_SIZE);
        dot.SetPivot(Vector2(0.5f, 0.5f));
    }
    m_endMark.Init(DOT_TEXTURE, END_MARK_SIZE, END_MARK_SIZE);
    m_endMark.SetPivot(Vector2(0.5f, 0.5f));
    for (auto& mark : m_spreadMarks)
    {
        mark.Init(DOT_TEXTURE, SPREAD_MARK_SIZE, SPREAD_MARK_SIZE);
        mark.SetPivot(Vector2(0.5f, 0.5f));
    }
}

TrajectoryLine::~TrajectoryLine()
{
}

void TrajectoryLine::Update()
{
    // 設定画面が開いている間と、スタート待ちの間は、今の表示のまま止める
    if (GameSettings::IsGameStopped())
    {
        return;
    }

    m_dotCount = 0;
    m_showEndMark = false;

    Player* player = FindGO<Player>("player");

    // 散弾の広がりの印
    UpdateSpreadMarks(player);

    // 即着弾の能力の時は、弾が落ちずにまっすぐ届くので、まっすぐな線にする
    if (player != nullptr && player->HasAbility(Player::enAbility_Hitscan))
    {
        UpdateHitscanLine(player);
        return;
    }

    // ---- 弾の発射と同じ条件を作る(Player::Shot と同じ) ----
    Vector3 direction = g_camera3D->GetForward();
    direction.Normalize();

    Vector3 position = g_camera3D->GetPosition();
    position += direction * Ball::SPAWN_DISTANCE;

    // ADS中は弾の速さと重力が変わる(Ball::Fire と同じ)
    bool ads = (player != nullptr) && player->IsAds();
    const float gravity = Ball::GetGravity(ads);

    Vector3 velocity = direction * Ball::GetSpeed(ads);
    const Vector3 hitOffset(0.0f, Ball::HIT_OFFSET_Y, 0.0f);

    // ---- 弾の動きを先に計算して、通り道を集める(Ball::Update と同じ) ----
    //  地面や壁との当たり(レイ判定)は重いので、1フレームずつではなく RAY_CHUNK フレーム分を
    //  まとめて1本の線で調べる。当たっていた時だけ、その間を1フレームずつ調べなおす
    //  (弾の曲がりは数フレームならほぼまっすぐなので、結果は1フレームずつ調べた時と同じ)
    const int maxStep = (int)(Ball::LIFE_TIME / Ball::DELTA_TIME + 0.5f);
    Vector3 stepPos[MAX_STEPS + 1];          // 各フレームの弾の位置(0 = 撃った所)
    int lastStep = maxStep;                  // 弾が何かに当たる(止まる)フレーム
    bool hitStage = false;   // 地面や壁に当たるか
    bool hitEnemy = false;   // 凧に当たるか
    Vector3 endPos = position + hitOffset;

    stepPos[0] = position + hitOffset;
    int chunkBegin = 1;                      // まだ地面や壁を調べていない最初のフレーム

    // chunkBegin 〜 last のフレームの間に地面や壁があるか、1フレームずつ調べる
    auto findStageHit = [&](int last) -> bool
    {
        for (int k = chunkBegin; k <= last; k++)
        {
            Vector3 stagePos;
            if (RayTestStage(stepPos[k - 1], stepPos[k], stagePos))
            {
                hitStage = true;
                endPos = stagePos;
                lastStep = k;
                return true;
            }
        }
        return false;
    };

    for (int step = 1; step <= maxStep && step <= MAX_STEPS; step++)
    {
        velocity.y -= gravity * Ball::DELTA_TIME;
        position += velocity * Ball::DELTA_TIME;

        Vector3 hitPos = position + hitOffset;
        Vector3 prevHitPos = stepPos[step - 1];
        stepPos[step] = hitPos;

        // 凧に当たるか(Ballと同じ判定)
        //  弾は1フレームに75cm以上進むが、凧の板は厚さ10cmしかない。
        //  今の位置だけ調べると板を飛びこえてしまう(線が赤くならない)ので、
        //  Ball と同じく、前の位置から今の位置までを細かく区切って、手前から順に調べる
        Vector3 move = hitPos - prevHitPos;
        int subSteps = (int)ceilf(move.Length() / Ball::HIT_CHECK_STEP);
        if (subSteps < 1)
        {
            subSteps = 1;
        }
        for (int s = 1; s <= subSteps && hitEnemy == false; s++)
        {
            Vector3 checkPos = prevHitPos + move * ((float)s / (float)subSteps);
            for (Enemy* enemy : Enemy::GetList())
            {
                if (enemy->IsAlive() && enemy->IsHit(checkPos, Ball::HIT_RADIUS))
                {
                    hitEnemy = true;
                    endPos = checkPos;
                    break;
                }
            }
        }
        if (hitEnemy)
        {
            // 凧より手前(まだ調べていないフレーム)に地面や壁があれば、そっちが先
            if (findStageHit(step - 1) == false)
            {
                lastStep = step;
            }
            else
            {
                hitEnemy = false;
            }
            break;
        }

        // RAY_CHUNK フレームたまったら(または最後のフレームなら)、まとめて地面や壁を調べる
        if (step - chunkBegin + 1 >= RAY_CHUNK || step == maxStep)
        {
            Vector3 stagePos;
            if (RayTestStage(stepPos[chunkBegin - 1], hitPos, stagePos) && findStageHit(step))
            {
                break;
            }
            chunkBegin = step + 1;
        }
        endPos = hitPos;
    }

    // ---- 点を画面に置く(DOT_STEP フレームごと。弾が止まるフレームより前だけ) ----
    const Vector4& color = hitEnemy ? COLOR_HIT_ENEMY : COLOR_NORMAL;

    for (int step = DOT_STEP; step < lastStep || (step == lastStep && hitStage == false && hitEnemy == false); step += DOT_STEP)
    {
        if (m_dotCount >= MAX_DOTS)
        {
            break;
        }
        const Vector3& point = stepPos[step];
        SpriteRender& dot = m_dots[m_dotCount];
        if (PlaceSprite(dot, point, 1.0f))
        {
            // 手前の凧の後ろを通っている所は、灰色にする
            dot.SetMulColor(IsBehindEnemy(point) ? COLOR_BEHIND : color);
            dot.Update();
            m_dotCount++;
        }
    }

    // 地面・壁・凧に当たる所に着弾マークを出す
    if (hitStage || hitEnemy)
    {
        if (PlaceSprite(m_endMark, endPos, 1.0f))
        {
            // 凧に当たる時の着弾マークは、その凧の表面にあるので灰色にしない
            bool behind = (hitEnemy == false) && IsBehindEnemy(endPos);
            m_endMark.SetMulColor(behind ? COLOR_BEHIND : color);
            m_endMark.Update();
            m_showEndMark = true;
        }
    }
}

void TrajectoryLine::UpdateHitscanLine(Player* player)
{
    // Player::FireHitscan と同じ計算で、当たる所を探す
    //  (まっすぐな線は、カメラから見ると真ん中の1点に重なって見えないので、点は出さず、
    //   当たる所に大きめの印(照準)だけを出す。凧に当たる時は赤、それ以外は水色)
    Vector3 start, end;
    bool hitEnemy = false;
    player->FindHitscanTarget(player->GetPelletDirection(0), start, end, hitEnemy, nullptr);

    if (PlaceSprite(m_endMark, end, 1.0f))
    {
        // 遠くても小さくならないように、大きさは決まった値にする
        m_endMark.SetScale(Vector3(HITSCAN_MARK_SCALE, HITSCAN_MARK_SCALE, 1.0f));
        m_endMark.SetMulColor(hitEnemy ? COLOR_HIT_ENEMY : COLOR_HITSCAN);
        m_endMark.Update();
        m_showEndMark = true;
    }
}

void TrajectoryLine::UpdateSpreadMarks(Player* player)
{
    // 散弾の時だけ、まわりの羽根(1〜4番目)が飛んでいく向きに小さな印を出す
    m_showSpreadMarks = false;
    if (player == nullptr || player->HasAbility(Player::enAbility_Shotgun) == false)
    {
        return;
    }
    const Vector3 cameraPos = g_camera3D->GetPosition();
    for (int i = 0; i < SPREAD_MARK_NUM; i++)
    {
        Vector3 point = cameraPos + player->GetPelletDirection(i + 1) * SPREAD_MARK_DISTANCE;
        Vector2 screenPos;
        g_camera3D->CalcScreenPositionFromWorldPosition(screenPos, point);
        m_spreadMarks[i].SetPosition(Vector3(screenPos.x, screenPos.y, 0.0f));
        m_spreadMarks[i].SetMulColor(COLOR_SPREAD);
        m_spreadMarks[i].Update();
    }
    m_showSpreadMarks = true;
}

bool TrajectoryLine::PlaceSprite(SpriteRender& sprite, const Vector3& worldPos, float baseScale)
{
    // カメラの後ろにある点は出さない
    Vector3 toPos = worldPos - g_camera3D->GetPosition();
    float depth = toPos.Dot(g_camera3D->GetForward());
    if (depth <= 1.0f)
    {
        return false;
    }

    // 画面上の位置(画面の中心が0,0)
    Vector2 screenPos;
    g_camera3D->CalcScreenPositionFromWorldPosition(screenPos, worldPos);
    sprite.SetPosition(Vector3(screenPos.x, screenPos.y, 0.0f));

    // 遠いほど小さく
    float scale = SCALE_BASE_DISTANCE / depth;
    scale = fmaxf(SCALE_MIN, fminf(scale, SCALE_MAX)) * baseScale;
    sprite.SetScale(Vector3(scale, scale, 1.0f));

    return true;
}

void TrajectoryLine::Render(RenderContext& rc)
{
    for (int i = 0; i < m_dotCount; i++)
    {
        m_dots[i].Draw(rc);
    }
    if (m_showEndMark)
    {
        m_endMark.Draw(rc);
    }
    if (m_showSpreadMarks)
    {
        for (auto& mark : m_spreadMarks)
        {
            mark.Draw(rc);
        }
    }
}
