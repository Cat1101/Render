#include "Input.h"

void Input::InitDirectInput(HINSTANCE hInstance, HWND hwnd)
{
    ThrowIfFailed(DirectInput8Create(hInstance, DIRECTINPUT_VERSION, IID_IDirectInput8,
                                     reinterpret_cast<void**>(m_dInput.GetAddressOf()), nullptr),
                  "DirectInput8Create");

    ThrowIfFailed(m_dInput->CreateDevice(GUID_SysMouse, m_mouse.GetAddressOf(), nullptr),
                  "CreateDevice (mouse)");
    ThrowIfFailed(m_dInput->CreateDevice(GUID_SysKeyboard, m_keyboard.GetAddressOf(), nullptr),
                  "CreateDevice (keyboard)");

    const DWORD flags = DISCL_FOREGROUND | DISCL_EXCLUSIVE;
    ThrowIfFailed(m_mouse->SetDataFormat(&c_dfDIMouse), "SetDataFormat (mouse)");
    ThrowIfFailed(m_mouse->SetCooperativeLevel(hwnd, flags), "SetCooperativeLevel (mouse)");
    ThrowIfFailed(m_keyboard->SetDataFormat(&c_dfDIKeyboard), "SetDataFormat (keyboard)");
    ThrowIfFailed(m_keyboard->SetCooperativeLevel(hwnd, flags), "SetCooperativeLevel (keyboard)");
}

void Input::Shutdown()
{
    m_keyboard.Reset();
    m_mouse.Reset();
    m_dInput.Reset();
}

void Input::UpdateInput()
{
    if (FAILED(m_keyboard->Acquire()) ||
        FAILED(m_keyboard->GetDeviceState(sizeof(m_keyboardState), m_keyboardState))) {
        ZeroMemory(m_keyboardState, sizeof(m_keyboardState));
    }
    if (FAILED(m_mouse->Acquire()) ||
        FAILED(m_mouse->GetDeviceState(sizeof(m_mouseState), &m_mouseState))) {
        m_mouseState = {};
    }
}

bool Input::GetKey(UINT key) {
    if(m_keyboardState[key] & 0x80) return true;
    return false;
}

bool Input::GetButton(UINT button) {
    if(m_mouseState.rgbButtons[button] & 0x80) return true;
    return false;
}

void Input::GetCursorPos(int *x, int *y) {
    *x = m_mouseState.lX;
    *y = m_mouseState.lY;
}
