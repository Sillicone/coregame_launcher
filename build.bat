@echo off
rem Load the MSVC environment if cl.exe isn't already available
where cl >nul 2>nul && goto build
set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "delims=" %%i in ('"%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VS=%%i"
if not defined VS goto novs
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1

:build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build || exit /b 1

pushd build
.\launcher.exe
popd
exit /b 0

:novs
echo Visual Studio with "Desktop development with C++" not found. Install VS Build Tools.
exit /b 1
