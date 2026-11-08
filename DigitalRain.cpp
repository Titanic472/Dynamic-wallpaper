#include <windows.h>
#include <iostream>
#include <SFML/Graphics.hpp>
#include <vector>
#include <list>

using namespace std;

// magic number to spawn worker behind icons
const int WM_SPAWN_WORKER = 0x052C;
#define START_Y 0
#define DEFAULT_FADE_SPEED 15
#define FONT_SIZE 24
#define COLUMN_SPAWN_CHANCE 10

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


struct fallingColumn{
    sf::Vector2f position;
    string columnValues = "";
    int fadeSpeed = DEFAULT_FADE_SPEED;
    bool fading = false;
};


char randomChar(){
    return ('A' + rand() % ('Z' - 'A' + 1));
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

    sf::Font font;
    if (!font.openFromFile("font.ttf")) {
        std::cerr << "Failed to load font." << std::endl;
        return -1;
    }
    sf::Text text(font);
    text.setCharacterSize(FONT_SIZE);

    // connect window to render
    sf::RenderWindow window(wallpaperWindow);

    //clock to ensure linear time dependency of updates
    sf::Clock clock;

    sf::Time updateInterval = sf::seconds(0.016f);
    sf::Time timeAccumulator = sf::Time::Zero;

    srand(time(nullptr));

    int availableSpawnSpace = screenWidth / FONT_SIZE;

    vector<fallingColumn> columns;

    while(running){
        sf::Time deltaTime = clock.restart();
        timeAccumulator += deltaTime;

        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        while (timeAccumulator >= updateInterval) {
            window.clear(sf::Color::Black);

            // generate new columns

            if(rand() % 100 < COLUMN_SPAWN_CHANCE){
                fallingColumn column;
                float posX = rand() % (availableSpawnSpace + 1) * FONT_SIZE;
                column.position = {posX, START_Y};
                cout << "created";
                columns.push_back(column);
                // column.fadeSpeed
            }

            // update existing columns

            for(int i = 0; i < columns.size(); ++i){
                fallingColumn& column = columns[i];
                if(column.position.y >= screenHeight - FONT_SIZE){
                    column.columnValues.erase (column.columnValues.begin());
                    if(column.columnValues.empty()){
                        columns.erase(columns.begin() + i);
                        --i;
                        continue;
                    }

                }
                else{
                    column.position.y += FONT_SIZE;
                    if(column.columnValues.size() <= column.fadeSpeed)
                        column.columnValues += string(1, randomChar());
                }
            }

            // draw columns
            for(const fallingColumn& column : columns){
                for(int i = 0; i < column.columnValues.size(); ++i){
                    sf::Vector2f position = column.position;
                    position.y -= i * FONT_SIZE;
                    sf::Color color;
                    if(i == 0)
                        color = sf::Color::White;
                    else
                        color = sf::Color(0, 255 * (column.fadeSpeed - i) / column.fadeSpeed, 0);
                    cout << 255 * (column.fadeSpeed - i) / column.fadeSpeed << endl;
                    drawChar(column.columnValues[i], position, color, text, window);
                }
            }

            window.display();

            timeAccumulator -= updateInterval;
        }
    }

    ReleaseDC(wallpaperWindow, hdc);

    return 0;
}