#include <windows.h>
#include <iostream>
#include <SFML/Graphics.hpp>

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


void drawChar(char charToDraw, sf::Vector2f position, sf::Color color, sf::Text &text, sf::RenderWindow &window){
    text.setString(string(1, charToDraw));
    text.setFillColor(color);
    text.setPosition(position);

    window.draw(text);
}


char randomChar(){
    return('A' + rand() % ('A' - '@'));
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

    WNDCLASSEXA windowClass = {};

    windowClass.cbSize           = sizeof(WNDCLASSEXA);
    windowClass.style            = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc      = DefWindowProcA;
    windowClass.hInstance        = GetModuleHandle(NULL);
    windowClass.lpszClassName    = "DynamicWallpaper";

    RegisterClassExA(&windowClass);

    int screenWidth = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYVIRTUALSCREEN);

    //origin is defaut to left most so no origin modification

    HWND wallpaperWindow = CreateWindowExA(
        0,
        "DynamicWallpaper",
        "MatrixxWallpaper",
        WS_POPUP | WS_VISIBLE,
        0,
        0,
        screenWidth,
        screenHeight,
        NULL,
        NULL,
        windowClass.hInstance,
        NULL
    );

    SetParent(wallpaperWindow, worker);

    HDC hdc = GetDC(wallpaperWindow);
    MSG msg = {0};

    bool running = true;
    int r = 0;

    sf::RenderWindow window(wallpaperWindow);

    sf::Font font;
    if (!font.openFromFile("font.ttf")) {
        std::cerr << "Failed to load font." << std::endl;
        return -1;
    }
    sf::Text text(font);
    text.setCharacterSize(24);

    srand(time(0));


    while(running){

        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        window.clear(sf::Color::Black);

        drawChar(randomChar(), {0, 0}, sf::Color::Green, text, window);

        window.display();
    }

    ReleaseDC(wallpaperWindow, hdc);



    return 0;
}