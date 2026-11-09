g++ DigitalRain.cpp -o DigitalRainStatic.exe -I./include -L./lib -DSFML_STATIC -static -lsfml-graphics-s -lsfml-window-s -lsfml-system-s -lopengl32 -lwinmm -lgdi32 -lfreetype -lharfbuzz
pause
@REM  to compile static version download SFML 3.1.0 from official site and move include and lib folders into project folder