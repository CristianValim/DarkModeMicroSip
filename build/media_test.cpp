// CI test: calls MediaQueryPlayingAsync and prints the result (-1 unknown, 0 not playing, 1 playing).
#include <windows.h>
#include <stdio.h>
#include "../microsip/MediaControl.h"

int main()
{
    HWND hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, NULL, NULL);
    MediaQueryPlayingAsync(hwnd, WM_APP + 1, 42);
    DWORD start = GetTickCount();
    MSG msg;
    while (GetTickCount() - start < 10000) {
        if (PeekMessageW(&msg, hwnd, WM_APP + 1, WM_APP + 1, PM_REMOVE)) {
            printf("media query result: tag=%d result=%d\n", (int)msg.wParam, (int)msg.lParam);
            return msg.lParam == -1 ? 2 : 0;
        }
        Sleep(20);
    }
    printf("media query: timeout\n");
    return 3;
}
