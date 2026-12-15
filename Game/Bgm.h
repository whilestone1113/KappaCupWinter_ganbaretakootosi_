#pragma once

// BGM(くり返し流す曲)をまとめて鳴らす
//  ・曲は Audiostock(オーディオストック)のもの。元のファイルから SoundSource で使える形にするのは SoundGen/make_bgm.py
//      タイトル: audiostock_866575 → Assets/sound_model/bgm_title.wav
//      ゲーム  : audiostock_171727 → Assets/sound_model/bgm_game.wav
//  ・同時に流れる曲は1つだけ。ほかの曲を Play すると、前の曲は止まる
//  ・音量は「全体の音量」(GameSettings::SetMasterVolume)で変わる
namespace Bgm
{
    enum EnBgm
    {
        enBgmNone = -1,
        enBgmTitle,     // タイトル画面
        enBgmGame,      // ゲーム中(店の前・試し打ち・本番・リザルト)
        enBgmNum
    };

    // 曲を読み込む(最初の1回だけ。曲が大きく時間がかかるので、ロード画面が出ている間に呼ぶ)
    void Register(EnBgm bgm);

    // 曲を最初から流す(くり返し)。同じ曲がもう流れている時は、何もしない
    void Play(EnBgm bgm);
    // 止める
    void Stop();
    // 今流れている曲(流れていない時は enBgmNone)
    EnBgm GetPlaying();

    // ギャラリーに出す曲の情報
    const wchar_t* GetName(EnBgm bgm);     // 「タイトルの曲」など
    int GetAudiostockNo(EnBgm bgm);         // Audiostock の作品番号
}
