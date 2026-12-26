@echo off
setlocal

set "ROOT=%~dp0"
set "SRC=%ROOT%src"
set "OBJ=%ROOT%build\obj"
set "OUT=%ROOT%build"
set "DIST=%ROOT%dist\Keyzen"

if exist "%ROOT%.tools\mingw32\mingw32\bin\g++.exe" (
    set "MINGW=%ROOT%.tools\mingw32\mingw32\bin"
)
if defined MINGW_BIN (
    set "MINGW=%MINGW_BIN%"
)
if defined MINGW (
    set "PATH=%MINGW%;%PATH%"
)

where g++ >nul 2>nul
if errorlevel 1 (
    echo MinGW g++ not found. Put its bin directory on PATH or set MINGW_BIN.
    exit /b 1
)
where windres >nul 2>nul
if errorlevel 1 (
    echo MinGW windres not found.
    exit /b 1
)

if not exist "%OBJ%" mkdir "%OBJ%"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%DIST%\data" mkdir "%DIST%\data"

set "CXXFLAGS=-std=c++98 -m32 -Os -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -DUNICODE -D_UNICODE -I"%SRC%""
set "LDFLAGS=-m32 -mwindows -static -static-libgcc -static-libstdc++ -s"

echo [1/4] Compiling resources
windres -I "%SRC%" -i "%SRC%\app.rc" -o "%OBJ%\app_res.o"
if errorlevel 1 exit /b 1

echo [2/4] Compiling sources
g++ %CXXFLAGS% -w -x c++ -c "%SRC%\third_party\miniz.c" -o "%OBJ%\miniz.o"
if errorlevel 1 exit /b 1
for %%F in (text content pinyin typing game http epub race main) do (
    g++ %CXXFLAGS% -c "%SRC%\%%F.cpp" -o "%OBJ%\%%F.o"
    if errorlevel 1 exit /b 1
)

echo [3/4] Linking
g++ %LDFLAGS% -o "%OUT%\Keyzen.exe" ^
    "%OBJ%\main.o" "%OBJ%\text.o" "%OBJ%\content.o" "%OBJ%\pinyin.o" ^
    "%OBJ%\typing.o" "%OBJ%\game.o" "%OBJ%\http.o" "%OBJ%\epub.o" ^
    "%OBJ%\race.o" ^
    "%OBJ%\miniz.o" "%OBJ%\app_res.o" ^
    -lwinhttp -lgdi32 -luser32 -lshell32 -lcomdlg32 -lole32 -luuid -lws2_32
if errorlevel 1 exit /b 1

echo [4/4] Copying data
copy /Y "%OUT%\Keyzen.exe" "%DIST%\Keyzen.exe" >nul
xcopy /E /I /Y "%ROOT%data\*.*" "%DIST%\data\" >nul
copy /Y "%ROOT%README.md" "%DIST%\README.md" >nul
copy /Y "%ROOT%THIRD_PARTY.md" "%DIST%\THIRD_PARTY.md" >nul
if exist "%ROOT%start.bat" copy /Y "%ROOT%start.bat" "%DIST%\start.bat" >nul

echo.
echo Build complete: %DIST%\Keyzen.exe
exit /b 0
