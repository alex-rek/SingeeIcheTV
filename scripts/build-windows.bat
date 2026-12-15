@echo off
rem Builds SingeeIcheTV for Windows (MSVC 2022 + Ninja). Set these first:
rem   QT_ROOT      Qt 6 prefix, e.g. C:\Qt\6.8.3\msvc2022_64
rem   MPV_ROOT     folder of an mpv-dev archive (libmpv)
rem   QUICKJS_ROOT install prefix of quickjs-ng
if "%QT_ROOT%"=="" echo Set QT_ROOT & exit /b 1
if "%MPV_ROOT%"=="" echo Set MPV_ROOT & exit /b 1
if "%QUICKJS_ROOT%"=="" echo Set QUICKJS_ROOT & exit /b 1
if "%VCVARS%"=="" set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
call "%VCVARS%" >nul
cd /d "%~dp0.."
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=%QT_ROOT% -DMPV_ROOT=%MPV_ROOT% -DQUICKJS_ROOT=%QUICKJS_ROOT% || exit /b 1
cmake --build build-win
rem Then: windeployqt --qmldir qml build-win\singeeichetv.exe, and put libmpv-2.dll next to the exe.
