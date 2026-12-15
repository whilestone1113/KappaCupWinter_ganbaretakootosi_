#include "stdafx.h"
#include "UiSound.h"
#include "GameSettings.h"
#include "sound/SoundSource.h"

namespace
{
    // [移動, 決定, もどる, 会話の文字, 合図の鈴](UiSound::EnSound の順)
    //  ResistWaveFileBank の番号(ほかの効果音は 0・10、BGM は 30・31 を使っている)
    const int   BANK_IDS[] = { 40, 41, 42, 43, 20 };
    const char* FILE_PATHS[] = {
        "Assets/sound_model/se/カーソル移動1_1.wav",
        "Assets/sound_model/se/決定ボタンを押す12.wav",
        "Assets/sound_model/se/キャンセル4_1.wav",
        "Assets/sound_model/talk_blip.wav",
        "Assets/sound_model/suzu.wav",   // Game/SoundGen/make_suzu.py で作った音
    };
    // 音の大きさ(決定の音は元が大きいので、少し下げてそろえる)
    const float VOLUMES[] = { 1.0f, 0.8f, 1.0f, 0.6f, 1.0f };
}

namespace UiSound
{
    void Register()
    {
        for (int i = 0; i < enSoundNum; i++)
        {
            g_soundEngine->ResistWaveFileBank(BANK_IDS[i], FILE_PATHS[i]);
        }
    }

    void Play(EnSound sound)
    {
        SoundSource* se = NewGO<SoundSource>(0);
        se->Init(BANK_IDS[sound]);
        if (se->GetXAudio2SourceVoice() == nullptr)
        {
            // ファイルが無いなどで、鳴らせなかった
            DeleteGO(se);
            return;
        }
        se->SetVolume(GameSettings::GetSeVolume() * VOLUMES[sound]);
        se->Play(false);
    }
}
