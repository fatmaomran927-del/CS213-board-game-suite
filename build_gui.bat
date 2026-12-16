@echo off
cd /d "%~dp0"
g++ -std=c++17 -O2 -static GUI.cpp XO_Game.cpp Numerical_Game.cpp Game11_Infinity.cpp Misere_Game.cpp Diamond_Game.cpp FourByFour_Game.cpp Pyramid_Game.cpp FiveByFiveGame.cpp Fourinarow_Game.cpp Memory_Game.cpp SUS_Game.cpp Word_Game.cpp -o BoardGames.exe -mwindows -lgdi32
if errorlevel 1 (echo BUILD FAILED) else (start BoardGames.exe)
pause
