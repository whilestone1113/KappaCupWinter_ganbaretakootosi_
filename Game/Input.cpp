#include "stdafx.h"
#include "Input.h"
#include "system/system.h"

namespace
{
    enum EnKey
    {
        enKeyClick,
        enKeySpace,
        enKeyShift,
        enKeyEnter,
        enKeyEsc,
        enKeyRClick,
        enKeyUp,
        enKeyDown,
        enKeyLeft,
        enKeyRight,
        enKeyW,
        enKeyS,
        enKeyA,
        enKeyD,
        enKeyTab,
        enKeyNum
    };
    const int KEY_CODES[enKeyNum] = {
        VK_LBUTTON, VK_SPACE, VK_LSHIFT, VK_RETURN, VK_ESCAPE, VK_RBUTTON,
        VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, 'W', 'S', 'A', 'D', VK_TAB
    };

    bool s_press[enKeyNum] = {};
    bool s_trigger[enKeyNum] = {};

    Vector2 s_moveKey = Vector2::Zero;
    Vector2 s_mouseDelta = Vector2::Zero;

    bool    s_isMouseInWindow = false;      // マウスがウィンドウの中にあるか
    Vector2 s_mouseUIPos = Vector2::Zero;   // マウスの位置(UIの座標。真ん中が0,0、右と上がプラス)

    bool s_isPadConnected = false;   // コントローラーがつながっているか
    bool s_isUsingPad = false;       // 最後に使ったのがコントローラーか
    int  s_padCheckTimer = 0;        // つながっているか調べるまでのフレーム数

    bool s_wantLock = false;      // インゲームがマウスを閉じ込めたいか
    bool s_wasLocked = false;     // 前のフレームで閉じ込めていたか
    bool s_wasActive = false;     // 前のフレームでウィンドウが選ばれていたか
    bool s_cursorHidden = false;  // カーソルを消しているか

    // コントローラーを触っているか(スティックは、少しのずれでは反応させない)
    bool IsPadTouched()
    {
        XINPUT_STATE state = {};
        if (XInputGetState(0, &state) != ERROR_SUCCESS)
        {
            return false;
        }
        const XINPUT_GAMEPAD& pad = state.Gamepad;
        const int stickOn = 10000;   // いっぱいに倒して 32767
        return pad.wButtons != 0
            || pad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD
            || pad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD
            || abs((int)pad.sThumbLX) > stickOn || abs((int)pad.sThumbLY) > stickOn
            || abs((int)pad.sThumbRX) > stickOn || abs((int)pad.sThumbRY) > stickOn;
    }

    bool IsDown(int vk)
    {
        return (GetAsyncKeyState(vk) & 0x8000) != 0;
    }

    void SetCursorVisible(bool visible)
    {
        // ShowCursorは回数を数える仕組みなので、切り替わる時だけ呼ぶ
        if (visible && s_cursorHidden)
        {
            ShowCursor(TRUE);
            s_cursorHidden = false;
        }
        else if (!visible && !s_cursorHidden)
        {
            ShowCursor(FALSE);
            s_cursorHidden = true;
        }
    }
}

namespace GameInput
{
    void Update()
    {
        // ゲームのウィンドウが選ばれている時だけ入力を受け付ける
        bool active = (g_hWnd != NULL && GetForegroundWindow() == g_hWnd);

        // ---- コントローラーがつながっているか ----
        // (つながっていない時、エンジンはキーボードをパッドのボタンとして扱う。
        //  例: Enter = STARTボタン。なのでSTARTなどは本物のコントローラーの時だけ使う)
        // 毎フレーム調べると重いので、1秒に1回だけ調べる
        if (s_padCheckTimer <= 0)
        {
            XINPUT_STATE state = {};
            s_isPadConnected = (XInputGetState(0, &state) == ERROR_SUCCESS);
            s_padCheckTimer = 60;
        }
        s_padCheckTimer--;

        // ---- キーとマウスボタン ----
        for (int i = 0; i < enKeyNum; i++)
        {
            bool down = active && IsDown(KEY_CODES[i]);
            s_trigger[i] = down && !s_press[i];
            s_press[i] = down;
        }

        // ウィンドウをクリックして選んだ瞬間は、射撃などにしない
        if (active && !s_wasActive)
        {
            for (bool& t : s_trigger) { t = false; }
        }
        s_wasActive = active;

        // ---- WASD ----
        s_moveKey = Vector2::Zero;
        if (active)
        {
            if (IsDown('A')) { s_moveKey.x -= 1.0f; }
            if (IsDown('D')) { s_moveKey.x += 1.0f; }
            if (IsDown('W')) { s_moveKey.y += 1.0f; }
            if (IsDown('S')) { s_moveKey.y -= 1.0f; }

            // ななめでも速くならないようにする
            float len = sqrtf(s_moveKey.x * s_moveKey.x + s_moveKey.y * s_moveKey.y);
            if (len > 1.0f)
            {
                s_moveKey.x /= len;
                s_moveKey.y /= len;
            }
        }

        // ---- マウスの位置(設定画面などで使う) ----
        s_isMouseInWindow = false;
        if (active)
        {
            POINT cursor;
            RECT client;
            GetCursorPos(&cursor);
            ScreenToClient(g_hWnd, &cursor);
            GetClientRect(g_hWnd, &client);
            float w = (float)(client.right - client.left);
            float h = (float)(client.bottom - client.top);
            if (w > 0.0f && h > 0.0f
                && cursor.x >= 0 && cursor.y >= 0 && cursor.x < client.right && cursor.y < client.bottom)
            {
                s_isMouseInWindow = true;
                s_mouseUIPos.x = ((float)cursor.x / w - 0.5f) * (float)UI_SPACE_WIDTH;
                s_mouseUIPos.y = (0.5f - (float)cursor.y / h) * (float)UI_SPACE_HEIGHT;
            }
        }

        // ---- マウスの移動量 ----
        // (Escは設定画面を開くのに使う。設定画面を開くとマウスは自由になる)
        bool lock = s_wantLock && active;
        s_mouseDelta = Vector2::Zero;

        if (lock)
        {
            // ウィンドウの中身の範囲(画面の座標)
            RECT client;
            GetClientRect(g_hWnd, &client);
            POINT leftTop = { client.left, client.top };
            POINT rightBottom = { client.right, client.bottom };
            ClientToScreen(g_hWnd, &leftTop);
            ClientToScreen(g_hWnd, &rightBottom);
            POINT center = { (leftTop.x + rightBottom.x) / 2, (leftTop.y + rightBottom.y) / 2 };

            // 閉じ込めた最初のフレームは、カーソルが飛んだ分を数えない
            if (s_wasLocked)
            {
                POINT pos;
                GetCursorPos(&pos);
                s_mouseDelta.x = (float)(pos.x - center.x);
                s_mouseDelta.y = (float)(pos.y - center.y);
            }

            // カーソルを真ん中に戻して、ウィンドウの外に出ないようにする
            SetCursorPos(center.x, center.y);
            RECT clip = { leftTop.x, leftTop.y, rightBottom.x, rightBottom.y };
            ClipCursor(&clip);
        }
        else if (s_wasLocked)
        {
            ClipCursor(nullptr);
        }

        SetCursorVisible(!lock);
        s_wasLocked = lock;

        // ---- 今、コントローラーで操作しているか ----
        //  最後に使ったほうにする(マウスは、机のゆれくらいの小さな動きでは切りかえない)
        bool isKeyMouseUsed = (s_moveKey.x != 0.0f || s_moveKey.y != 0.0f
            || fabsf(s_mouseDelta.x) + fabsf(s_mouseDelta.y) > 3.0f);
        for (bool press : s_press)
        {
            isKeyMouseUsed = isKeyMouseUsed || press;
        }
        if (s_isPadConnected == false || isKeyMouseUsed)
        {
            s_isUsingPad = false;
        }
        else if (IsPadTouched())
        {
            s_isUsingPad = true;
        }
    }

    void SetMouseLock(bool lock)
    {
        s_wantLock = lock;
    }

    Vector2 GetMoveKey() { return s_moveKey; }
    Vector2 GetMouseDelta() { return s_mouseDelta; }

    bool IsShotTrigger() { return s_trigger[enKeyClick]; }
    bool IsJumpTrigger() { return s_trigger[enKeySpace]; }
    bool IsDashPress() { return s_press[enKeyShift]; }
    bool IsAdsPress() { return s_press[enKeyRClick]; }
    bool IsDecideTrigger()
    {
        return s_trigger[enKeyEnter] || s_trigger[enKeySpace] || s_trigger[enKeyClick];
    }

    // ---- 設定画面などのメニュー用 ----
    bool IsPadConnected() { return s_isPadConnected; }
    bool IsUsingPad() { return s_isUsingPad; }

    bool IsPadTrigger(EnButton button)
    {
        return s_isPadConnected && g_pad[0]->IsTrigger(button);
    }

    bool IsEscTrigger() { return s_trigger[enKeyEsc]; }
    bool IsMenuDecideTrigger() { return s_trigger[enKeyEnter] || s_trigger[enKeySpace]; }
    bool IsSkipTrigger() { return s_trigger[enKeyTab]; }
    bool IsMenuUpPress() { return s_press[enKeyUp] || s_press[enKeyW]; }
    bool IsMenuDownPress() { return s_press[enKeyDown] || s_press[enKeyS]; }
    bool IsMenuLeftPress() { return s_press[enKeyLeft] || s_press[enKeyA]; }
    bool IsMenuRightPress() { return s_press[enKeyRight] || s_press[enKeyD]; }

    bool IsClickTrigger() { return s_trigger[enKeyClick]; }
    bool IsClickPress() { return s_press[enKeyClick]; }

    bool GetMouseUIPosition(Vector2& pos)
    {
        pos = s_mouseUIPos;
        return s_isMouseInWindow;
    }
}
