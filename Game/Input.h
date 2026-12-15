#pragma once

// キーボードとマウスの入力をまとめる(コントローラーと同時に使える)
//
//  移動      : W A S D
//  視点      : マウス
//  射撃      : 左クリック
//  (ジャンプ  : スペース … ジャンプはなくしたので、今は使っていない)
//  ダッシュ  : 左シフト
//  ADS      : 右クリック(押している間)
//  決定      : エンター / スペース / 左クリック
//  Esc       : 設定画面を開く / 閉じる(ゲーム中は一時停止して、マウスが自由になる)
namespace GameInput
{
    // 毎フレーム1回、K2Engine::Execute の前に呼ぶ
    void Update();

    // インゲーム中はtrue。マウスを画面の中に閉じ込めて、カーソルを消す
    void SetMouseLock(bool lock);

    // WASDの入力(-1.0〜1.0)
    Vector2 GetMoveKey();

    // このフレームのマウスの移動量(ピクセル。右と下がプラス)
    Vector2 GetMouseDelta();

    bool IsShotTrigger();    // 左クリック
    bool IsJumpTrigger();    // スペース
    bool IsDashPress();      // 左シフト
    bool IsAdsPress();       // 右クリック(押している間ADS)
    bool IsDecideTrigger();  // エンター / スペース / 左クリック

    // 本物のコントローラーがつながっているか
    bool IsPadConnected();
    // 今、コントローラーで操作しているか(最後に使ったのが、キーボード・マウスではなくコントローラーか)
    bool IsUsingPad();
    // コントローラーのボタンを押した瞬間か。コントローラーがつながっていない時は必ず false
    // (つながっていない時、エンジンはキーボードをボタン扱いする。例: Enter = START)
    bool IsPadTrigger(EnButton button);

    // ---- 設定画面などのメニュー用 ----
    bool IsEscTrigger();         // Esc
    bool IsMenuDecideTrigger();  // エンター / スペース
    bool IsSkipTrigger();        // Tab(店主との会話をとばす)
    bool IsMenuUpPress();        // ↑ / W
    bool IsMenuDownPress();      // ↓ / S
    bool IsMenuLeftPress();      // ← / A
    bool IsMenuRightPress();     // → / D
    bool IsClickTrigger();       // 左クリック(押した瞬間)
    bool IsClickPress();         // 左クリック(押している間)

    // マウスの位置(UIの座標。画面の真ん中が0,0、右と上がプラス)
    // マウスがウィンドウの外にある時は false
    bool GetMouseUIPosition(Vector2& pos);
}
