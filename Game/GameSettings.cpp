#include "stdafx.h"
#include "GameSettings.h"
#include <cstdio>

namespace
{
    const char* SETTINGS_FILE = "settings.ini";

    float s_masterVolume = GameSettings::DEFAULT_MASTER_VOLUME;
    float s_seVolume = GameSettings::DEFAULT_SE_VOLUME;
    float s_mouseSensitivity = GameSettings::DEFAULT_MOUSE_SENSITIVITY;
    float s_padSensitivity = GameSettings::DEFAULT_PAD_SENSITIVITY;
    bool  s_isMenuOpen = false;
    bool  s_isWaitingStart = false;
    bool  s_isFreeWalk = false;
    bool  s_isPractice = false;
    bool  s_isGodUnlocked = false;      // 「神業」がえらべるか(保存する)
    bool  s_isOneShotUnlocked = false;  // 「神の羽子板」が使えるか(保存する)
    bool  s_isOneShotOn = true;         // 「神の羽子板」を使うか(保存する)
    GameSettings::EnDifficulty s_difficulty = GameSettings::enDifficultyEasy;

    float Clamp(float v, float minV, float maxV)
    {
        if (v < minV) { return minV; }
        if (v > maxV) { return maxV; }
        return v;
    }

    // 全体の音量を、XAudio2のマスターボイスに反映する
    void ApplyMasterVolume()
    {
        if (g_soundEngine == nullptr) { return; }
        IXAudio2MasteringVoice* master = g_soundEngine->GetMasteringVoice();
        if (master != nullptr)
        {
            master->SetVolume(s_masterVolume);
        }
    }
}

namespace GameSettings
{
    void Load()
    {
        FILE* fp = nullptr;
        if (fopen_s(&fp, SETTINGS_FILE, "r") == 0 && fp != nullptr)
        {
            char key[64];
            float value;
            while (fscanf_s(fp, "%63[^=]=%f\n", key, (unsigned)sizeof(key), &value) == 2)
            {
                if (strcmp(key, "masterVolume") == 0) { s_masterVolume = value; }
                else if (strcmp(key, "seVolume") == 0) { s_seVolume = value; }
                else if (strcmp(key, "mouseSensitivity") == 0) { s_mouseSensitivity = value; }
                else if (strcmp(key, "padSensitivity") == 0) { s_padSensitivity = value; }
                else if (strcmp(key, "godUnlocked") == 0) { s_isGodUnlocked = (value > 0.5f); }
                else if (strcmp(key, "oneShotUnlocked") == 0) { s_isOneShotUnlocked = (value > 0.5f); }
                else if (strcmp(key, "oneShotOn") == 0) { s_isOneShotOn = (value > 0.5f); }
            }
            fclose(fp);
        }

        // ファイルが書き換えられていても、おかしな値にならないようにする
        s_masterVolume = Clamp(s_masterVolume, VOLUME_MIN, VOLUME_MAX);
        s_seVolume = Clamp(s_seVolume, VOLUME_MIN, VOLUME_MAX);
        s_mouseSensitivity = Clamp(s_mouseSensitivity, SENSITIVITY_MIN, SENSITIVITY_MAX);
        s_padSensitivity = Clamp(s_padSensitivity, SENSITIVITY_MIN, SENSITIVITY_MAX);

        ApplyMasterVolume();
    }

    void Save()
    {
        FILE* fp = nullptr;
        if (fopen_s(&fp, SETTINGS_FILE, "w") != 0 || fp == nullptr)
        {
            return;
        }
        fprintf(fp, "masterVolume=%.2f\n", s_masterVolume);
        fprintf(fp, "seVolume=%.2f\n", s_seVolume);
        fprintf(fp, "mouseSensitivity=%.2f\n", s_mouseSensitivity);
        fprintf(fp, "padSensitivity=%.2f\n", s_padSensitivity);
        fprintf(fp, "godUnlocked=%d\n", s_isGodUnlocked ? 1 : 0);
        fprintf(fp, "oneShotUnlocked=%d\n", s_isOneShotUnlocked ? 1 : 0);
        fprintf(fp, "oneShotOn=%d\n", s_isOneShotOn ? 1 : 0);
        fclose(fp);
    }

    void ResetToDefault()
    {
        s_masterVolume = DEFAULT_MASTER_VOLUME;
        s_seVolume = DEFAULT_SE_VOLUME;
        s_mouseSensitivity = DEFAULT_MOUSE_SENSITIVITY;
        s_padSensitivity = DEFAULT_PAD_SENSITIVITY;
        ApplyMasterVolume();
    }

    float GetMasterVolume() { return s_masterVolume; }
    void SetMasterVolume(float volume)
    {
        s_masterVolume = Clamp(volume, VOLUME_MIN, VOLUME_MAX);
        ApplyMasterVolume();
    }

    float GetSeVolume() { return s_seVolume; }
    void SetSeVolume(float volume) { s_seVolume = Clamp(volume, VOLUME_MIN, VOLUME_MAX); }

    float GetMouseSensitivity() { return s_mouseSensitivity; }
    void SetMouseSensitivity(float rate) { s_mouseSensitivity = Clamp(rate, SENSITIVITY_MIN, SENSITIVITY_MAX); }

    float GetPadSensitivity() { return s_padSensitivity; }
    void SetPadSensitivity(float rate) { s_padSensitivity = Clamp(rate, SENSITIVITY_MIN, SENSITIVITY_MAX); }

    bool IsMenuOpen() { return s_isMenuOpen; }
    void SetMenuOpen(bool open) { s_isMenuOpen = open; }

    bool IsWaitingStart() { return s_isWaitingStart; }
    void SetWaitingStart(bool wait) { s_isWaitingStart = wait; }

    bool IsFreeWalk() { return s_isFreeWalk && s_isMenuOpen == false; }
    void SetFreeWalk(bool walk) { s_isFreeWalk = walk; }

    bool IsPractice() { return s_isPractice; }
    void SetPractice(bool practice) { s_isPractice = practice; }

    bool IsGameStopped() { return s_isMenuOpen || (s_isWaitingStart && s_isPractice == false); }

    EnDifficulty GetDifficulty() { return s_difficulty; }
    void SetDifficulty(EnDifficulty difficulty) { s_difficulty = difficulty; }
    bool IsGod() { return s_difficulty == enDifficultyGod; }
    int GetClearScore()
    {
        switch (s_difficulty)
        {
        case enDifficultyHard: return CLEAR_SCORE_HARD;
        case enDifficultyGod:  return CLEAR_SCORE_GOD;
        default:               return CLEAR_SCORE_EASY;
        }
    }
    float GetKiteSpeedRate()
    {
        switch (s_difficulty)
        {
        case enDifficultyHard: return HARD_KITE_SPEED_RATE;
        case enDifficultyGod:  return GOD_KITE_SPEED_RATE;
        default:               return 1.0f;
        }
    }

    bool IsGodUnlocked() { return s_isGodUnlocked; }
    void UnlockGod() { s_isGodUnlocked = true; Save(); }
    bool IsOneShotUnlocked() { return s_isOneShotUnlocked; }
    void UnlockOneShot() { s_isOneShotUnlocked = true; s_isOneShotOn = true; Save(); }
    bool IsOneShotOn() { return s_isOneShotUnlocked && s_isOneShotOn; }
    void SetOneShotOn(bool on) { s_isOneShotOn = on; Save(); }
}
