@echo off
rem Imports the Blender assets and rebuilds both maps.
"D:\Fortnite\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%~dp0..\TattooShop.uproject" -run=pythonscript -script="%~dp0setup_project.py" -unattended -nopause -nosplash -stdout -AllowCommandletRendering > "%~dp0setup.log" 2>&1
exit /b %ERRORLEVEL%
