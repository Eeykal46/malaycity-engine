@echo off
rem Downloads the game data (about 2 GB) into the "data" folder next to malaycity.exe.
rem It can be closed and started again: the download continues where it stopped.
cd /d "%~dp0"
start "" /wait /b malaycity.exe --download
echo.
pause
