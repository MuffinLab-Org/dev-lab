#include <windows.h>

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CLOSE:
            MessageBoxA(hWnd, "这个窗口不能关闭！", "提示", MB_OK);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    const char className[] = "NoCloseWinClass";
    WNDCLASSA wc = {0};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = className;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);

    if (!RegisterClassA(&wc))
    {
        MessageBoxA(NULL, "注册窗口类失败！", "错误", MB_ICONERROR);
        return 0;
    }

    HWND hWnd = CreateWindowExA(
        0,
        className,
        "无法关闭的窗口",
        WS_OVERLAPPEDWINDOW,
        200, 200, 400, 250,
        NULL, NULL, hInstance, NULL
    );

    if (hWnd == NULL)
    {
        MessageBoxA(NULL, "创建窗口失败！", "错误", MB_ICONERROR);
        return 0;
    }

    EnableMenuItem(GetSystemMenu(hWnd, FALSE), SC_CLOSE, MF_GRAYED);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}