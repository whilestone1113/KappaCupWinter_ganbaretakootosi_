#pragma once

#include "k2EnginePreCompile.h"
#include <random>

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

    // 凧を全部しまって、ゲームが始まった時と同じように num 体出しなおす
    //  (試し打ちを始める時・終わった時に呼ぶ)
    void ResetEnemies(int num);

    // ---- 読み込み ----
    //  ラグ対策: 読み込みを1フレームでまとめてせず、何フレームかに分けて少しずつ行う
    //  (1フレームが何秒も止まると、ウィンドウが「応答なし」になって落ちたように見えるため)
    //  Start() は読み込みが終わるまで false を返す(エンジンが次のフレームでまた呼ぶ)
    float GetLoadProgress() const;          // 読み込みの進み具合(0.0〜1.0。ロード画面のゲージ)
    bool  IsLoaded() const { return m_loadStep >= enLoad_Done; }

    static constexpr int ENEMY_NUM = 5;              // 最初に出す凧の数
    static constexpr int PRACTICE_ENEMY_NUM = 4;     // 試し打ちの間に飛ばしておく凧の数
private:
    enum EnLoadStep
    {
        enLoad_Map,       // マップ(地形・屋台・当たり判定)
        enLoad_Player,    // プレイヤーとカメラ
        enLoad_Objects,   // 予測線・能力の演出・店主
        enLoad_Enemies,   // 凧(何フレームかに分けて作る)
        enLoad_Sky,       // 空とボス
        enLoad_Hud,       // 文字やゲージ
        enLoad_Done
    };
    void LoadStep();              // 読み込みを1段進める
    void LoadHud();               // 文字やゲージを作る(読み込みの最後)
    int  GetEnemyPoolTotal() const;   // 先に作っておく凧の数(全部)
    int  m_loadStep = enLoad_Map;
    int  m_createdEnemyNum = 0;   // 作り終わった凧の数
    static constexpr int ENEMIES_PER_FRAME = 6;   // 1フレームで作る凧の数

    void DeleteInGameObjects();   // インゲームのオブジェクトを全部片づける(自分も消す)
    void SpawnFirstEnemies(int num);  // 最初の凧を、高さをばらけさせて num 体出す

    // ---- 難易度とボス ----
    void UpdateDifficulty();      // 時間がたつほど難易度を上げる
    void UpdateBoss(float deltaTime); // ボスを出す・HPを表示する
    void UpdateSpawn();               // 飛んでいる凧が足りなければ補充する(試し打ち中も使う)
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
    FontRender m_difficultyFont;       // 左上の「難易度　難しい」(今どの難易度で遊んでいるか)
    SpriteRender m_settingsIcon;       // 左上の設定の歯車(上に難易度を書く。「ESC / X」で設定画面を開けることを見せる)
    bool CanOpenSettings() const;      // 今、設定画面を開けるか
    bool m_shownOneShotOn = false;     // 左上の表示に「神の羽子板」を書いているか
    void UpdateDifficultyFont();       // 左上の難易度の表示を作る(設定画面で神の羽子板を切りかえた時も)

    std::mt19937 m_rand{ std::random_device{}() };

    // 凧の補充
    //  難易度 0.0 → 1.0 に合わせて、MIN から MAX へだんだん変わる
    static constexpr int   ENEMY_NUM_MIN = 5;          // 飛んでいる凧の数(最初)
    static constexpr int   ENEMY_NUM_MAX = 10;         // 飛んでいる凧の数(一番むずかしい時)
    static constexpr int   ENEMY_NUM_BOSS = 4;         // ボスと戦っている間の凧の数(ボスに集中できるよう少なめ)
    static constexpr int   SPECIAL_MAX_NUM = 3;        // 能力付与(金の凧)が同時に飛んでいてよい数
    static constexpr int   ENEMY_POOL_PER_TYPE = 8;    // 種類ごとに先に作っておく凧の数(使い回す。護衛のタンクの分も入れて多め)
    // 紫の凧(「神業」だけ。当てると減点、逃げきると得点)
    static constexpr int   PURPLE_POOL_NUM = 4;        // 先に作っておく数(「神業」の時だけ作る)
    static constexpr int   PURPLE_MAX_NUM = 3;         // 同時に飛んでいてよい数
    static constexpr float PURPLE_RATE_MIN = 0.12f;    // 補充の時に紫の凧になる割合(最初)
    static constexpr float PURPLE_RATE_MAX = 0.22f;    // 〃(一番むずかしい時)
    static constexpr float SPAWN_INTERVAL_MIN = 1.0f;  // 補充する間隔(最初)
    static constexpr float SPAWN_INTERVAL_MAX = 0.4f;  // 補充する間隔(一番むずかしい時)
    // 「神業」の時は、こちらを使う(凧が多く、補充も速い)
    static constexpr int   GOD_ENEMY_NUM_MIN = 8;
    static constexpr int   GOD_ENEMY_NUM_MAX = 14;
    static constexpr int   GOD_ENEMY_NUM_BOSS = 7;
    static constexpr float GOD_SPAWN_INTERVAL_MIN = 0.5f;
    static constexpr float GOD_SPAWN_INTERVAL_MAX = 0.2f;
    float m_spawnTimer = 0.0f;

    // 難易度(0.0〜1.0)。ボスが出る時に 1.0 になる
    float m_difficulty = 0.0f;

    // ボス
    static constexpr float BOSS_APPEAR_TIME = 60.0f;   // 残り時間がこの秒数になったらボスが出る
    static constexpr float MESSAGE_TIME = 3.0f;        // 「ボス撃破！」の文字を出しておく秒数
    Enemy*     m_boss = nullptr;
    bool       m_isBossSpawned = false;
    bool       m_wasBossDefeated = false;
    float      m_messageTimer = 0.0f;
    float      m_messageSubHalfWidth = 0.0f;   // 「+3000点」の幅の半分(大きさ1の時)
    FontRender m_messageFont;          // 「ボス撃破！」(筆文字。大きく出て、すっと消える)
    FontRender m_messageSubFont;       // その下の「+3000点」
    void UpdateBossMessage();          // 「ボス撃破！」の大きさと透明度を、出てからの時間に合わせる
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