#pragma once

// ゲームの設定(音量・視点感度)をまとめて持つ
//  ・値は settings.ini に保存して、次に起動した時も使う
//  ・設定画面は SettingsMenu
namespace GameSettings
{
    // 設定できる範囲
    constexpr float VOLUME_MIN = 0.0f;
    constexpr float VOLUME_MAX = 1.0f;
    constexpr float SENSITIVITY_MIN = 0.1f;
    constexpr float SENSITIVITY_MAX = 3.0f;

    // 初期値
    constexpr float DEFAULT_MASTER_VOLUME = 0.8f;
    constexpr float DEFAULT_SE_VOLUME = 1.0f;
    constexpr float DEFAULT_MOUSE_SENSITIVITY = 1.0f;
    constexpr float DEFAULT_PAD_SENSITIVITY = 1.0f;

    // ファイルから読み込む(起動時に1回)。ファイルが無ければ初期値
    void Load();
    // ファイルに保存する
    void Save();
    // 全部初期値に戻す
    void ResetToDefault();

    // 全体の音量(0.0〜1.0)。変えるとすぐに全部の音に反映される
    float GetMasterVolume();
    void  SetMasterVolume(float volume);

    // 効果音の音量(0.0〜1.0)。SoundSource::SetVolume に渡す
    float GetSeVolume();
    void  SetSeVolume(float volume);

    // マウス感度の倍率(1.0 = 標準)
    float GetMouseSensitivity();
    void  SetMouseSensitivity(float rate);

    // コントローラー(右スティック)感度の倍率(1.0 = 標準)
    float GetPadSensitivity();
    void  SetPadSensitivity(float rate);

    // 設定画面が開いているか(開いている間はゲームを止める)
    bool IsMenuOpen();
    void SetMenuOpen(bool open);

    // ロード画面でスタートを押すのを待っているか(待っている間はゲームを止める)
    bool IsWaitingStart();
    void SetWaitingStart(bool wait);

    // スタート前に、店の外を歩いているか(店主に話しかける前)
    //  ゲームは止めたまま(凧も時間も動かない)で、プレイヤーの移動と視点だけ動かせる
    bool IsFreeWalk();
    void SetFreeWalk(bool walk);

    // ゲームを止めるか(設定画面が開いている、またはスタート待ち)
    bool IsGameStopped();

    // ---- 難易度(タイトル画面でえらぶ。ファイルには保存しない) ----
    enum EnDifficulty
    {
        enDifficultyEasy,   // かんたん(もとのまま)
        enDifficultyHard,   // 難しい(凧の動きが2倍、クリアに必要な点数が多い)
    };
    constexpr int   CLEAR_SCORE_EASY = 1700;       // かんたん: この点数以上でクリア
    constexpr int   CLEAR_SCORE_HARD = 2500;       // 難しい  : この点数以上でクリア
    constexpr float HARD_KITE_SPEED_RATE = 2.0f;   // 難しい  : 凧の動きの速さの倍率

    EnDifficulty GetDifficulty();
    void SetDifficulty(EnDifficulty difficulty);
    int   GetClearScore();       // クリアに必要な点数
    float GetKiteSpeedRate();    // 凧の動きの速さの倍率(かんたん = 1.0)
}
