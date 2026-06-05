@echo off
echo Building Snakes and Ladders fixed frontend...

g++ -std=c++17 -g main.cpp Board.cpp Players.cpp Minigames.cpp GameManager.cpp Frontend.cpp -o game.exe -I sfml\include -L sfml\lib -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system

if errorlevel 1 (
    echo.
    echo Build failed. Check the compiler error above.
    pause
    exit /b 1
)

copy sfml\bin\sfml-audio-3.dll . >nul
copy sfml\bin\sfml-graphics-3.dll . >nul
copy sfml\bin\sfml-window-3.dll . >nul
copy sfml\bin\sfml-system-3.dll . >nul

echo.
echo Build successful. Starting game...
game.exe
pause
