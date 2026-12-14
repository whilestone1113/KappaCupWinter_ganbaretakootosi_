#include "stdafx.h"
#include "Ball.h"
#include "Enemy.h"
#include "GameSettings.h"

namespace
{
    // 使っていない弾を置いておく場所
    const Vector3 PARK_POSITION(0.0f, -50000.0f, 0.0f);

    // 「神の羽子板」の羽根のダメージ(ボスのHPより大きければ一撃)
    const int ONE_SHOT_DAMAGE = 9999;
}

int Ball::GetDamage()
{
    // 「神の羽子板」(神業をクリアしたごほうび)を使っている時は、ボスも一撃
    return GameSettings::IsOneShotOn() ? ONE_SHOT_DAMAGE : 1;
}

void Ball::Create()
{
    // 重い処理(モデルの読み込みと当たり判定づくり)は、ここで1回だけ
    //  レイトレーシングは使っていない(Game・Title で切っている)ので、レイトレの世界には登録しない
    //  (登録すると、弾の数だけ読み込みとタイトルへ戻る時の片付けが重くなり、画面が固まる原因になる)
    m_modelRender.SetRaytracingWorld(false);
    m_modelRender.Init("Assets/hane_model/hane.tkm");

    m_isDead = true;
    m_physicsGhost.CreateSphere(PARK_POSITION, Quaternion::Identity, HIT_RADIUS);
    Park();
}

void Ball::Park()
{
    m_isDead = true;
    m_physicsGhost.SetPosition(PARK_POSITION);
}

void Ball::Fire(Vector3 position, Vector3 direction, bool ads)
{
    m_position = position;

    // 弾の速度と重力(ADS中は速くて、あまり落ちない)
    m_velocity = direction * GetSpeed(ads);
    m_gravity = GetGravity(ads);

    m_timer = 0.0f;
    m_spinAngle = 0.0f;
    m_isDead = false;

    // 球の進行方向にモデルを向ける
    m_rotation.SetRotationYFromDirectionXZ(direction);

    // モデルの位置
    Vector3 modelPosition = m_position;
    modelPosition += m_modelOffset;

    m_modelRender.SetPosition(modelPosition);
    m_modelRender.SetRotation(m_rotation);
    m_modelRender.Update();

    // 当たり判定の位置
    Vector3 physicsPosition = m_position;
    physicsPosition += m_hitBoxOffset;
    m_physicsGhost.SetPosition(physicsPosition);
}

void Ball::Update()
{
    if (m_isDead)
    {
        return;
    }

    UpdateFlying();

    // 何かに当たった・時間切れになったら、しまう
    if (m_isDead)
    {
        Park();
    }
}

void Ball::UpdateFlying()
{
    float deltaTime = DELTA_TIME;

    // 動く前の当たり判定の位置(凧との当たり判定で、通り道を調べるのに使う)
    Vector3 prevPhysicsPosition = m_position;
    prevPhysicsPosition += m_hitBoxOffset;

    // 重力
    m_velocity.y -= m_gravity * deltaTime;

    // 球を移動
    m_position += m_velocity * deltaTime;

    // 時間を計測
    m_timer += deltaTime;

    if (m_timer >= LIFE_TIME)
    {
        m_isDead = true;
    }

    // 当たり判定の位置
    Vector3 physicsPosition = m_position;
    physicsPosition += m_hitBoxOffset;

    m_physicsGhost.SetPosition(physicsPosition);

    // 他の物体との衝突を確認
    PhysicsWorld::GetInstance()->ContactTest(
        &m_physicsGhost.GetbtCollisionObject(),
        [this](const btCollisionObject& contactObject)
        {
            // 何かに当たったら球を消す
            m_isDead = true;
        }
    );

  
    // 進行方向にモデルを向ける
    Vector3 direction = m_velocity;
    direction.Normalize();

    Quaternion directionRot;
    directionRot.SetRotationYFromDirectionXZ(direction);

    // 回転角を進める
    m_spinAngle += m_spinSpeed * deltaTime;

    Quaternion spinRot;
    spinRot.SetRotationDegZ(m_spinAngle);

    // 先にスピン、その後に進行方向へ向ける
    m_rotation = spinRot;
    m_rotation.Multiply(directionRot);

    // モデルの位置
    Vector3 modelPosition = m_position;
    modelPosition += m_modelOffset;

    m_modelRender.SetPosition(modelPosition);
    m_modelRender.SetRotation(m_rotation);
    m_modelRender.Update();




   
    // 敵との当たり判定
    //  弾は1フレームに50cm以上進むが、凧の板は厚さ10cmしかない。
    //  今の位置だけ調べると、板を飛びこえてすり抜けることがあるので、
    //  前のフレームの位置から今の位置までを細かく区切って、手前から順に調べる
    Vector3 move = physicsPosition - prevPhysicsPosition;
    int steps = (int)ceilf(move.Length() / HIT_CHECK_STEP);
    if (steps < 1)
    {
        steps = 1;
    }
    for (int s = 1; s <= steps; s++)
    {
        Vector3 checkPosition = prevPhysicsPosition + move * ((float)s / (float)steps);

        for (Enemy* enemy : Enemy::GetList())
        {
            // 落下中の敵には当たらない
            if (enemy->IsAlive() == false)
            {
                continue;
            }

            // 黄色い部分(薄い箱)に弾が触れたか調べる
            if (enemy->IsHit(checkPosition, HIT_RADIUS))
            {
                enemy->AddHole(checkPosition);   // 当たった所に穴(黒いしみ)
                enemy->Damage(GetDamage());
                m_isDead = true;
                return;
            }
        }
    }
}


void Ball::Render(RenderContext& rc)
{
    if (!m_isDead)
    {
        m_modelRender.Draw(rc);
    }
}