@echo off
setlocal
cd /d "%~dp0"
:menu
cls
echo Dev Exploration Lab v1.1.0 - Windows x64
echo.
echo 1. WBOIT transparency comparison
echo 2. CPU / Workers / GPU Update and Bone Palette benchmark
echo 3. Runtime DX11 / DX12 Renderer DLL swap
echo 4. Containment boss AI
echo 5. Exit
choice /c 12345 /n /m "Select: "
if errorlevel 5 exit /b
if errorlevel 4 goto boss
if errorlevel 3 goto renderer
if errorlevel 2 goto update
start "" /d "%~dp0WBOIT\x64\Release" "%~dp0WBOIT\x64\Release\WboitBenchmark.exe"
goto menu
:update
pushd "%~dp0Update-Break-Even\x64\Release"
Dx11UpdateBreakEven.exe
echo Exit code: %errorlevel%
pause
popd
goto menu
:renderer
start "" /d "%~dp0Runtime-Renderer-Swap\x64\Release" "%~dp0Runtime-Renderer-Swap\x64\Release\real_dx_switch.exe"
goto menu
:boss
start "" /d "%~dp0Containment" "%~dp0Containment\build\Release\Containment.exe"
goto menu
