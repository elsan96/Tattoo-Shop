@echo off
rem Builds the finished game into "Tattoo Shop\Game".
call "D:\Fortnite\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%~dp0..\TattooShop.uproject" -noP4 -utf8output -nocompileeditor -installed -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -archive -archivedirectory="%~dp0..\..\Game" > "%~dp0package.log" 2>&1
exit /b %ERRORLEVEL%
