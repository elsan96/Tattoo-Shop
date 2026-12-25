@echo off
rem Compiles the game code for the editor.
call "D:\Fortnite\UE_5.9\Engine\Build\BatchFiles\Build.bat" TattooShopEditor Win64 Development -project="%~dp0..\TattooShop.uproject" -waitmutex -MaxParallelActions=6 > "%~dp0build.log" 2>&1
exit /b %ERRORLEVEL%
