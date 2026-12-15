#pragma once

// メニューの操作音(カーソル移動・決定・もどる)と、会話の文字の音をまとめて鳴らす
//  ・タイトル・ギャラリー・設定画面・店主の質問・リザルトで使う
//  ・操作音は 効果音ラボ のもの(Assets/sound_model/se。ギャラリーに名前を出している)
//  ・会話の文字の音は自作(SoundGen/make_talk_blip.py)
//  ・音量は「効果音の音量」(GameSettings::SetSeVolume)で変わる
namespace UiSound
{
    enum EnSound
    {
        enMove,     // えらんでいる項目が変わった
        enDecide,   // 決定
        enCancel,   // もどる・閉じる・いいえ
        enTalk,     // 会話の文字が出る時の「ピッ」
        enBell,     // 合図の鈴(「スタート！」の時と、残り時間が0になった時)
        enSoundNum
    };

    // 音を読み込む(最初の1回だけ)
    void Register();

    void Play(EnSound sound);
}
