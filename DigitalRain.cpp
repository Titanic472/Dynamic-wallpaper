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

    WNDCLASSEXA window;

    window.cbSize           = sizeof(WNDCLASSEXA);
    window.style            = CS_HREDRAW | CS_VREDRAW;
    window.lpfnWndProc      = DefWindowProcA;
    window.hInstance        = GetModuleHandle(NULL);
    window.lpszClassName    = "DynamicWallpaper";

    RegisterClassExA(&wc)



    return 0;
}