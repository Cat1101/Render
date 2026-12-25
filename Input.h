//
// Created by kotk4 on 02.09.2024.
//

#ifndef RENDER_INPUT_H
#define RENDER_INPUT_H

#include "Render/Inc/DxUtils.h"
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>

class Input{
private:
    inline static DIMOUSESTATE m_mouseState;
    inline static BYTE m_keyboardState[256];

    inline static ComPtr<IDirectInput8> m_dInput;

    inline static ComPtr<IDirectInputDevice8> m_mouse;
    inline static ComPtr<IDirectInputDevice8> m_keyboard;
public:
    static void InitDirectInput(HINSTANCE hInstance, HWND hwnd);

    static void Shutdown();
    static void UpdateInput();

    static bool GetKey(UINT key);
    static bool GetButton(UINT button);
    static void GetCursorPos(int* x, int* y);
};

#endif //RENDER_INPUT_H
