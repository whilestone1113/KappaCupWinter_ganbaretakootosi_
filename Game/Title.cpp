#include "stdafx.h"
#include "Title.h"
#include "Loading.h"
#include "Input.h"
#include "GameSettings.h"
#include "SettingsMenu.h"

bool Title::Start()
{
    // 効果音の登録と設定の読み込みは、最初の1回だけ行う
    static bool s_soundRegistered = false;
    if (s_soundRegistered == false)
    {
        g_soundEngine->ResistWaveFileBank(0, "Assets/sound_model/oto.wav");
        g_soundEngine->ResistWaveFileBank(10, "Assets/tako_model/kami.wav");
        GameSettings::Load();
        s_soundRegistered = true;
    }

    m_titleFont.SetText(L"TITLE");                              // ゲーム名に変えてください
    m_titleFont.SetPosition(Vector3(-150.0f, 100.0f, 0.0f));
    m_titleFont.SetScale(3.0f);

    m_guideFont.SetText(L"PRESS A BUTTON / CLICK");
    m_guideFont.SetPosition(Vector3(-290.0f, -150.0f, 0.0f));   // 文字の幅(484×1.2)の半分だけ左へ
    m_guideFont.SetScale(1.2f);

    m_settingsGuideFont.SetText(L"ESC / START : 設定");
    m_settingsGuideFont.SetPosition(Vector3(-165.0f, -250.0f, 0.0f));   // 文字の幅(約412×0.8)の半分だけ左へ
    m_settingsGuideFont.SetScale(0.8f);
    m_settingsGuideFont.SetColor(Vector4(0.75f, 0.8f, 0.9f, 1.0f));

    return true;
}

void Title::Update()
{
    // 設定画面が開いている間は、タイトルの操作を受け付けない
    if (GameSettings::IsMenuOpen())
    {
        return;
    }

    // 設定画面を開く
    if (GameInput::IsEscTrigger() || GameInput::IsPadTrigger(enButtonStart))
    {
        SettingsMenu::Open();
        return;
    }

    if (g_pad[0]->IsTrigger(enButtonA) || GameInput::IsDecideTrigger())
    {
        // ロード画面を出してから、インゲームへ(Gameはロード画面が作る)
        // 優先度を高くして、インゲームの文字より上に描く
        NewGO<Loading>(10, "loading");
        DeleteGO(this);
    }
}

void Title::Render(RenderContext& rc)
{
    m_titleFont.Draw(rc);
    m_guideFont.Draw(rc);
    m_settingsGuideFont.Draw(rc);
}