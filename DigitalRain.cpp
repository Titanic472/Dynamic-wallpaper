#include <windows.h>
#include <iostream>

using namespace std;

// magic number to spawn worker behind icons
const int WM_SPAWN_WORKER = 0x052C;

BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    // SHELLDLL_DefView is object containing icons
    HWND defView = FindWindowExA(hwnd, NULL, "SHELLDLL_DefView", NULL); // searches direct child of hwnd window

    // defView is located at the same level as newly created worker
    if(defView != NULL){
        // searching for direct sibling of defView
        HWND hwndNextSibling = GetWindow(hwnd, GW_HWNDNEXT);
        HWND worker = FindWindowExA(NULL, hwnd, "WorkerW", NULL);

        *(HWND*)lParam = worker;

        return FALSE;
    }


    return TRUE; // Continue enumeration
}

int main(){
    //get progman
    HWND progman = FindWindow("Progman", NULL);
    if (!progman) {
        cerr << "Failed to find Progman.\n";
        return -1;
    }
    //send message to spawn worker behind icons
    SendMessageTimeout(progman, WM_SPAWN_WORKER, 0, 0, SMTO_NORMAL, 1000, nullptr);

    // find worker

    HWND worker = NULL;
    EnumWindows(EnumWindowsProc, (LPARAM)&worker);

    if (!worker) {
        std::cerr << "Failed to locate WorkerW desktop layer." << std::endl;
        return -1;
    }

    WNDCLASSEXA window = {};

    window.cbSize           = sizeof(WNDCLASSEXA);
    window.style            = CS_HREDRAW | CS_VREDRAW;
    window.lpfnWndProc      = DefWindowProcA;
    window.hInstance        = GetModuleHandle(NULL);
    window.lpszClassName    = "DynamicWallpaper";

    RegisterClassExA(&window);

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    HWND wallpaperWindow = CreateWindowExA(
        WS_EX_TOOLWINDOW,
        "DynamicWallpaper",
        "MatrixxWallpaper",
        WS_VISIBLE | WS_POPUP,
        0,
        0,
        screenWidth,
        screenHeight,
        NULL,
        NULL,
        window.hInstance,
        NULL
    );

    SetParent(wallpaperWindow, worker);
    // not working
    // SetWindowPos(
    //     wallpaperWindow, HWND_TOP,
    //     0, 0,
    //     0, 0,
    //     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE
    // );

    HDC hdc = GetDC(wallpaperWindow);
    MSG msg = {0};

    bool running = true;

    while(running){

        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        HBRUSH brush = CreateSolidBrush(RGB(0, 0, 0));
        RECT rect = {0, 0, screenWidth, screenHeight};
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);

        Sleep(16);
    }

    ReleaseDC(wallpaperWindow, hdc);



    return 0;
}