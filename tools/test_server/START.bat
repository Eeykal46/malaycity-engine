@echo off
setlocal EnableExtensions
rem Batch, tools/test_server/START.bat, Windows 10 / 11. Opens the MALAYCITY test server (open.mp + SampVoice Plus) with one click.
rem "START.bat check" = no questions, no firewall change (CI).
title MALAYCITY TEST SERVER
cd /d "%~dp0"
set "RULE=MALAYCITY test server"
set "EXE=%~dp0Server\omp-server.exe"

if not exist "%EXE%" (
  echo.
  echo  The server files are not here.
  echo  Close this window, RIGHT click the zip, choose "Extract All", then open START.bat in the new folder.
  echo.
  pause
  exit /b 1
)

set "SYS32=%SystemRoot%\SysWOW64"
if not exist "%SYS32%" set "SYS32=%SystemRoot%\System32"
if not exist "%SYS32%\msvcp140.dll" goto runtime
if not exist "%SYS32%\vcruntime140.dll" goto runtime
goto port

:runtime
echo.
echo  Windows needs the Microsoft Visual C++ runtime (x86) once.
echo  Official download: https://aka.ms/vs/17/release/vc_redist.x86.exe
echo  Install it, then open START.bat again.
echo.
if /i "%~1"=="check" exit /b 1
start "" "https://aka.ms/vs/17/release/vc_redist.x86.exe"
pause
exit /b 1

:port
netstat -ano -p udp | findstr /r /c:":7777 " >nul
if errorlevel 1 goto firewall
echo.
echo  Another server is already using port 7777. Close it first, then open START.bat again.
echo.
if /i "%~1"=="check" exit /b 1
pause
exit /b 1

:firewall
if /i "%~1"=="check" goto address
netsh advfirewall firewall show rule name="%RULE%" verbose 2>nul | findstr /i /l /c:"%EXE%" >nul
if not errorlevel 1 goto address
echo.
echo  First time only: Windows asks for permission, so phones on your WiFi can reach this server. Choose YES.
echo.
rem UDP, this program only, devices on the same network only
powershell -NoProfile -ExecutionPolicy Bypass -Command "$e=$env:EXE; $r=$env:RULE; $q=[char]34; try { Start-Process netsh -Verb RunAs -Wait -WindowStyle Hidden -ArgumentList ('advfirewall firewall add rule name='+$q+$r+$q+' dir=in action=allow protocol=udp remoteip=localsubnet profile=any program='+$q+$e+$q) } catch { Write-Host ' Not allowed. If Windows asks again, tick Private and Public, then Allow access.' }"

:address
set "IP="
for /f "usebackq delims=" %%a in (`powershell -NoProfile -ExecutionPolicy Bypass -Command "$c=Get-NetIPConfiguration -ErrorAction SilentlyContinue | Where-Object { $_.IPv4DefaultGateway -and $_.NetAdapter.Status -eq 'Up' } | Select-Object -First 1; if ($c) { @($c.IPv4Address)[0].IPAddress }"`) do set "IP=%%a"
if not defined IP set "IP=(type ipconfig to see it)"
title PHONE ADDRESS  %IP%:7777   -   MALAYCITY TEST SERVER
echo.
echo  ============================================================
echo.
echo     PHONE ADDRESS:   %IP%:7777
echo.
echo     App: gear, SA-MP, Server Address, type it, then PLAY.
echo     The phone must be on the same WiFi as this computer.
echo     In the game: hold TALK for voice, type /menu for the tests.
echo.
echo     The address stays in the title of this window.
echo     Close this window to stop the server.
echo.
echo  ============================================================
echo.
cd Server
omp-server.exe
echo.
echo  The server stopped. If you did not close it: send Server\log.txt
if /i not "%~1"=="check" pause
