#pragma once

#include "k2EnginePreCompile.h"
#include <random>
#include "ControlHint.h"

class Player;
class GameCamera;
class Enemy;

class Game : public IGameObject
{
public:
    bool Start();
    void Update();
    void Render(RenderContext& rc);


    // 時間切れになったか
    bool IsTimeUp() const { return m_isTimeUp; }
    void EndGame();         // 時間切れで、リザルトへ進む
    void ReturnToTitle();   // 設定画面の「タイトルへ戻る」で、ゲームをやめてタイトルへ

    // 崖下(谷)から凧を1体出す。startY = 出てくる高さ
    void SpawnEnemy(float startY = -2300.0f);
private:
    void DeleteInGameObjects();   // インゲームのオブジェクトを全部片づける(自分も消す)

    // ---- 難易度とボス ----
    void UpdateDifficulty();      // 時間がたつほど難易度を上げる
    void UpdateBoss(float deltaTime); // ボスを出す・HPを表示する
    void SpawnBoss();
    void SpawnBossGuard(int slot);    // ボスの前に、護衛のタンクを1体出す(slot = 横のならび 0〜)
    void UpdateBossGuards(float deltaTime); // 護衛が減ったら補充する。ボスを倒したら護衛をやめさせる
    int  CountBossGuards() const;     // 今いる護衛の数
    int  GetTargetEnemyNum() const;   // 今、飛ばしておく凧の数
    float GetSpawnInterval() const;   // 今の補充の間隔(秒)

    // プレイヤー
    Player* player = nullptr;

    // ゲームカメラ
    GameCamera* gameCamera = nullptr;

    //空
    SkyCube* m_skyCube = nullptr;


    static constexpr float TIME_LIMIT = 180.0f;   // 3分 = 180秒
    float      m_timeLimit = TIME_LIMIT;
    bool       m_isTimeUp = false;     // 0になったらtrue
    FontRender m_timerFont;            // 時間の表示

    // 操作説明のヒント(左下。右下はスコア、下の真ん中は連射のゲージなので空いている左下に出す)
    static constexpr float HINT_LEFT = -920.0f;   // 左はし
    static constexpr float HINT_TOP = -365.0f;    // 見出しの上はし
    static constexpr float HINT_SCALE = 0.55f;    // 文字の大きさ
    static constexpr float HINT_ALPHA = 0.85f;    // ゲームのじゃまにならないよう少しうすく
    ControlHint m_hint;

    std::mt19937 m_rand{ std::random_device{}() };
    int m_lastSpawnDefeated = 0;

    // 凧の補充
    //  難易度 0.0 → 1.0 に合わせて、MIN から MAX へだんだん変わる
    static constexpr int   ENEMY_NUM = 5;              // 最初に出す凧の数
    static constexpr int   ENEMY_NUM_MIN = 5;          // 飛んでいる凧の数(最初)
    static constexpr int   ENEMY_NUM_MAX = 10;         // 飛んでいる凧の数(一番むずかしい時)
    static constexpr int   ENEMY_NUM_BOSS = 4;         // ボスと戦っている間の凧の数(ボスに集中できるよう少なめ)
    static constexpr int   ENEMY_POOL_PER_TYPE = 8;    // 種類ごとに先に作っておく凧の数(使い回す。護衛のタンクの分も入れて多め)
    static constexpr float SPAWN_INTERVAL_MIN = 1.0f;  // 補充する間隔(最初)
    static constexpr float SPAWN_INTERVAL_MAX = 0.4f;  // 補充する間隔(一番むずかしい時)
    float m_spawnTimer = 0.0f;

    // 難易度(0.0〜1.0)。ボスが出る時に 1.0 になる
    float m_difficulty = 0.0f;

    // ボス
    static constexpr float BOSS_APPEAR_TIME = 60.0f;   // 残り時間がこの秒数になったらボスが出る
    static constexpr float MESSAGE_TIME = 3.0f;        // 「ボス出現」などの文字を出しておく秒数
    Enemy*     m_boss = nullptr;
    bool       m_isBossSpawned = false;
    bool       m_wasBossDefeated = false;
    float      m_messageTimer = 0.0f;
    FontRender m_messageFont;          // 「BOSS 出現!」「BOSS 撃破!」
    FontRender m_bossHpFont;           // ボスのHPの文字(BOSS 25/40)
    // ボスのHPバー(黒いふちの、緑のゲージ)
    static constexpr float BOSS_HP_BAR_WIDTH = 800.0f;   // ゲージの長さ
    static constexpr float BOSS_HP_BAR_HEIGHT = 26.0f;   // ゲージの太さ
    static constexpr float BOSS_HP_BAR_EDGE = 5.0f;      // 黒いふちの太さ
    static constexpr float BOSS_HP_BAR_Y = 185.0f;       // ゲージの真ん中の高さ(画面の真ん中が0、上が+)
    SpriteRender m_bossHpFrame;        // 黒いふち
    SpriteRender m_bossHpBack;         // ゲージの後ろ(減った所)
    SpriteRender m_bossHpGauge;        // 緑のゲージ
    float      m_bossHpRate = 1.0f;    // 表示しているゲージの長さ(0.0〜1.0)。本当のHPに少しずつ近づける

    // ボスの護衛(ボスの前に出て、弾を邪魔するタンク)
    static constexpr int   BOSS_GUARD_NUM = 3;           // 護衛の数(ボスの前に横にならぶ)
    static constexpr float BOSS_GUARD_INTERVAL = 6.0f;   // 減った護衛を補充する間隔(秒)
    static constexpr float BOSS_GUARD_DISTANCE = 700.0f; // ボスからプレイヤーのほうへ、どれだけ前に出るか
    static constexpr float BOSS_GUARD_SPACING = 450.0f;  // 護衛どうしの横の間かく
    float m_guardTimer = 0.0f;
};