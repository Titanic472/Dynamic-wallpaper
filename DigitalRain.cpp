#include <windows.h>
#include <iostream>
#include <SFML/Graphics.hpp>
#include <vector>
#include <list>
#include <random>

using namespace std;

// magic number to spawn worker behind icons
const int WM_SPAWN_WORKER = 0x052C;
// fix if doesn't work on win 11
const bool IS_WIN_11 = true;
#define FONT_SIZE 24
#define START_Y -FONT_SIZE
#define DEFAULT_FADE_SPEED 20
#define MIN_FLICKER_TIME 8
#define MAX_FLICKER_RANGE 8
#define FIRST_LETTER_COLOR 100, 100, 100
#define COLUMN_COLOR_R 100
#define COLUMN_COLOR_G 0
#define COLUMN_COLOR_B 0
#define COLUMN_SPAWN_CHANCE 140
#define CHAR_SWAP_CHANCE 6
#define SINGLE_FRAME_TIME 0.1f

BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    // SHELLDLL_DefView is object containing icons
    HWND defView = FindWindowExA(hwnd, NULL, "SHELLDLL_DefView", NULL); // searches direct child of hwnd window

    // defView is located at the same level as newly created worker
    if(defView != NULL){
        // searching for direct sibling of defView
        // HWND hwndNextSibling = GetWindow(hwnd, GW_HWNDNEXT);
        if(IS_WIN_11)
            // *(HWND*)lParam = FindWindowExA(hwnd, NULL, "WorkerW", NULL); // worker is progman's child
            *(HWND*)lParam = defView;
        else
            *(HWND*)lParam = FindWindowExA(NULL, hwnd, "WorkerW", NULL); // worker is progman's sibling located between progman and SHELLDLL_DefView

        return FALSE;
    }


    return TRUE; // Continue enumeration
}


void drawChar(char charToDraw, sf::Vector2f position, sf::Color color, sf::Text &text, sf::RenderTexture &textureBuffer){
    text.setString(string(1, charToDraw));
    text.setFillColor(color);
    text.setPosition(position);

    textureBuffer.draw(text);
}


struct fallingColumn{
    sf::Vector2f position;
    list<char> columnValues;
    int fadeSpeed = DEFAULT_FADE_SPEED;
    int flicker_time;
    int flicker_speed;
    int fading = 0;
};


char randomChar(){
    return ('A' + rand() % ('Z' - 'A' + 1));
}

int main(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    //get progman
    HWND progman = FindWindow("Progman", NULL);
    if (!progman) {
        cerr << "Failed to find Progman.\n";
        return -1;
    }
    //send message to spawn worker behind icons
    SendMessageTimeout(progman, WM_SPAWN_WORKER, 0xD, 1, SMTO_NORMAL, 1000, nullptr);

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

    HWND parent = IS_WIN_11 ? progman : worker;

    SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(parent));

    DWORD ex = IS_WIN_11 ? (WS_EX_LAYERED | WS_EX_NOACTIVATE) : WS_EX_NOACTIVATE;

    HWND wallpaperWindow = CreateWindowExA(
        ex,
        "DynamicWallpaper",
        "MatrixxWallpaper",
        WS_CHILD,
        0,
        0,
        screenWidth,
        screenHeight,
        parent,
        NULL,
        windowClass.hInstance,
        NULL
    );

    if(IS_WIN_11){
        if (!SetLayeredWindowAttributes(wallpaperWindow, 0, 255, LWA_ALPHA))
            std::cout << "SetLayeredWindowAttributes blad: " << GetLastError() << "\n";
        SetParent(wallpaperWindow, progman);
        SetWindowPos(
            wallpaperWindow, 
            worker, // in win 11 mode it is defwiew, change later
            0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE
        );
    }
    else
        SetParent(wallpaperWindow, worker);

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

    // load glow shader
    sf::RenderTexture textureBuffer(sf::Vector2u(screenWidth, screenHeight));
    sf::Shader glowShader;
    if (!glowShader.loadFromFile("glow_shader.frag", sf::Shader::Type::Fragment)) {
        std::cerr << "Failed to load shader." << std::endl;
        return -1;
    }

    glowShader.setUniform("u_texture", sf::Shader::CurrentTexture);
    glowShader.setUniform("u_intensity", 1.6f);

    //clock to ensure linear time dependency of updates
    sf::Clock clock;

    sf::Time updateInterval = sf::seconds(SINGLE_FRAME_TIME);
    sf::Time timeAccumulator = sf::Time::Zero;

    // BETTER RANDOM
    srand(time(nullptr));
    static random_device rd;
    static mt19937 gen(rd());
    uniform_int_distribution<> d100(0, 99);

    int availableSpawnSpace = screenWidth / FONT_SIZE;
    uniform_int_distribution<> randomizeSpawnPosition(0, availableSpawnSpace);


    vector<fallingColumn> columns;

    while(running){
        sf::Time deltaTime = clock.restart();
        timeAccumulator += deltaTime;

        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        bool updated = false;

        while (timeAccumulator >= updateInterval) {
            textureBuffer.clear(sf::Color::Black);

            // generate new columns
            // handles multiple spawns at the same time
            int spawn = COLUMN_SPAWN_CHANCE;
            while(d100(gen) < spawn){
                spawn -= 100;
                fallingColumn column;
                float posX = randomizeSpawnPosition(gen) * FONT_SIZE;
                column.flicker_time = MIN_FLICKER_TIME + rand() % (MAX_FLICKER_RANGE + 1);
                column.position = {posX, START_Y};

                columns.push_back(column);
            }

            // update existing columns

            for(int i = 0; i < columns.size(); ++i){
                fallingColumn& column = columns[i];
                if(column.position.y >= screenHeight - FONT_SIZE){
                    column.columnValues.pop_back();
                    column.fading += 1;
                    if(column.columnValues.empty()){
                        columns.erase(columns.begin() + i);
                        --i;
                        continue;
                    }

                }
                else{
                    column.position.y += FONT_SIZE;
                    if(column.columnValues.size() <= column.fadeSpeed)
                        column.columnValues.push_front(randomChar());
                    else{
                        column.columnValues.pop_back();
                        column.columnValues.push_front(randomChar());
                    }
                }
            }

            // draw columns
            for(fallingColumn& column : columns){
                int i = 0;
                for(char &letter : column.columnValues){
                    if(d100(gen) < CHAR_SWAP_CHANCE)
                        letter = randomChar();
                    sf::Vector2f position = column.position;
                    position.y -= i * FONT_SIZE;
                    sf::Color color;
                    if(i == 0 && column.fading == 0)
                        color = sf::Color(FIRST_LETTER_COLOR);
                    else{
                        float fraction = (column.fadeSpeed - i - column.fading) / (float)column.fadeSpeed;
                        color = sf::Color(COLUMN_COLOR_R * fraction, COLUMN_COLOR_G * fraction, COLUMN_COLOR_B * fraction);
                    }

                    drawChar(letter, position, color, text, textureBuffer);
                    ++i;
                }
            }

            // displaying full screen as texture on sprite to apply shader
            textureBuffer.display();

            timeAccumulator -= updateInterval;
            updated = true;
        }

        if (updated) {
            window.clear(sf::Color::Black);

            sf::Sprite screenSprite(textureBuffer.getTexture());

            // draw glowing letter background
            window.draw(screenSprite, &glowShader);
            // draw letters
            // window.draw(screenSprite, sf::BlendMode(sf::BlendMode::Factor::One, sf::BlendMode::Factor::One));

            window.display();
        }
        Sleep(1);
    }

    return 0;
}