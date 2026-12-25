#include "D3D.h"
#include "Timer.h"
#include "Input.h"
#include <exception>
#include <filesystem>

namespace {
    bool resizePending = false;
    bool minimized = false;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
static void RunLoop(HWND hwnd);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
    const char CLASS_NAME[] = "Sample Window Class";

    WNDCLASS wc = { };

    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH) CreateSolidBrush(RGB(220, 220, 230));

    RegisterClass(&wc);

    HWND hwnd = CreateWindowExA(0, CLASS_NAME, "Test Window", WS_OVERLAPPEDWINDOW, 10, 10,
                                SCREEN_WIDTH, SCREEN_HEIGHT,
                                NULL, NULL, hInstance, NULL);

    if(hwnd == NULL) return 1;

    ShowWindow(hwnd, nShowCmd);

    try {
        // Assets and shaders are deployed alongside the executable.
        wchar_t executable[32768];
        const auto length = GetModuleFileNameW(nullptr, executable, std::size(executable));
        if (!length || length == std::size(executable)) {
            throw std::runtime_error("Cannot locate Render.exe");
        }
        std::filesystem::current_path(std::filesystem::path(executable).parent_path());
        Input::InitDirectInput(hInstance, hwnd);
        D3D_Init(hwnd);
        RunLoop(hwnd);
    } catch (const std::exception& error) {
        D3D_Clean();
        Input::Shutdown();
        OutputDebugStringA(error.what());
        MessageBoxA(nullptr, error.what(), "Render error", MB_OK | MB_ICONERROR);
        return 1;
    }

    D3D_Clean();
    Input::Shutdown();
    return 0;
}

static void RunLoop(HWND hwnd)
{
    Timer frameTimer;
    frameTimer.Start();

    MSG msg = { };
    while (true) {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                return;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (minimized) {
            WaitMessage();
            frameTimer.Restart();
            continue;
        }

        if (resizePending) {
            RECT rect{};
            GetClientRect(hwnd, &rect);
            D3D_Resize(rect.right - rect.left, rect.bottom - rect.top);
            resizePending = false;
            frameTimer.Restart();
        }

        const float dt = frameTimer.GetMsElapsed();
        frameTimer.Restart();
        Input::UpdateInput();
        if (Input::GetKey(DIK_ESCAPE)) {
            PostMessage(hwnd, WM_CLOSE, 0, 0);
            continue;
        }
        D3D_Render(dt);
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam){
    switch (uMsg) {
        case WM_SIZE:
            minimized = wParam == SIZE_MINIMIZED || !LOWORD(lParam) || !HIWORD(lParam);
            resizePending = !minimized;
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        default:
            break;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
