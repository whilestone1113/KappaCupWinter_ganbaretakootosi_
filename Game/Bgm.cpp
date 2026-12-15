#include "stdafx.h"
#include "Bgm.h"
#include "sound/SoundSource.h"

namespace
{
    // [タイトル, ゲーム](Bgm::EnBgm の順)
    //  ResistWaveFileBank の番号(効果音は 0・10・20 を使っている)
    const int      BANK_IDS[] = { 30, 31 };
    const char*    FILE_PATHS[] = {
        "Assets/sound_model/bgm_title.wav",
        "Assets/sound_model/bgm_game.wav",
    };
    const wchar_t* NAMES[] = { L"タイトルの曲", L"ゲームの曲" };
    const int      AUDIOSTOCK_NOS[] = { 866575, 171727 };
    // 曲の音量(効果音より少し小さく。2曲とも元の大きさはだいたい同じ)
    const float    VOLUMES[] = { 0.3f, 0.3f };

    bool         s_isRegistered[Bgm::enBgmNum] = {};
    SoundSource* s_source = nullptr;
    Bgm::EnBgm   s_playing = Bgm::enBgmNone;

    bool IsValid(Bgm::EnBgm bgm)
    {
        return bgm > Bgm::enBgmNone && bgm < Bgm::enBgmNum;
    }
}

namespace Bgm
{
    void Register(EnBgm bgm)
    {
        if (IsValid(bgm) == false || s_isRegistered[bgm]) { return; }
        g_soundEngine->ResistWaveFileBank(BANK_IDS[bgm], FILE_PATHS[bgm]);
        s_isRegistered[bgm] = true;
    }

    void Play(EnBgm bgm)
    {
        if (IsValid(bgm) == false)
        {
            Stop();
            return;
        }
        if (bgm == s_playing && s_source != nullptr)
        {
            return;
        }
        Stop();
        Register(bgm);   // (読み込んでいなかった時のため)

        s_source = NewGO<SoundSource>(0, "bgm");
        s_source->Init(BANK_IDS[bgm]);
        if (s_source->GetXAudio2SourceVoice() == nullptr)
        {
            // ファイルが無いなどで、鳴らせなかった
            DeleteGO(s_source);
            s_source = nullptr;
            return;
        }
        s_source->SetVolume(VOLUMES[bgm]);
        s_source->Play(true);
        s_playing = bgm;
    }

    void Stop()
    {
        if (s_source != nullptr)
        {
            // DeleteGO だけだと消えるのが少し後なので、先に音を止める
            if (s_source->GetXAudio2SourceVoice() != nullptr)
            {
                s_source->Stop();
            }
            DeleteGO(s_source);
            s_source = nullptr;
        }
        s_playing = enBgmNone;
    }

    EnBgm GetPlaying()
    {
        return s_playing;
    }

    const wchar_t* GetName(EnBgm bgm)
    {
        return IsValid(bgm) ? NAMES[bgm] : L"";
    }

    int GetAudiostockNo(EnBgm bgm)
    {
        return IsValid(bgm) ? AUDIOSTOCK_NOS[bgm] : 0;
    }
}
