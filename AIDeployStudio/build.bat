@echo off
setlocal
set "QTBIN=D:\Qt\5.14.2\mingw73_32\bin"
set "MINGWBIN=D:\Qt\Tools\mingw730_32\bin"
if exist "%QTBIN%\qmake.exe" set "PATH=%QTBIN%;%PATH%"
if exist "%MINGWBIN%\mingw32-make.exe" set "PATH=%MINGWBIN%;%PATH%"
cd /d "%~dp0"
if not exist build mkdir build
cd build
qmake ..\aideploy_studio.pro
if errorlevel 1 (
    echo [ERROR] qmake failed. Please check Qt 5.14.2 installation.
    pause
    exit /b 1
)
mingw32-make -j4
if errorlevel 1 (
    echo [ERROR] build failed.
    pause
    exit /b 1
)
echo.
echo Build OK: %~dp0build\dist\AIDeployStudio.exe
pause