@echo off
setlocal
cd /d "%~dp0"
if not defined VCPKG_ROOT (
  echo Set VCPKG_ROOT to your local vcpkg installation first.
  echo Install dependencies: vcpkg install sqlite3:x86-windows-static hunspell:x86-windows-static
  exit /b 1
)
if not exist "%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" exit /b 1
cmake -S . -B build -A Win32 "-DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x86-windows-static "-DLEXI_IMGUI_DIR=%LEXI_IMGUI_DIR%"
if errorlevel 1 exit /b 1
cmake --build build --config Release
if errorlevel 1 exit /b 1
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 exit /b 1
if not exist dist mkdir dist
copy /Y build\Release\Lexi.asi dist\ || exit /b 1
copy /Y build\Release\LexiPreview.exe dist\ || exit /b 1
if exist build\Release\LexiDX9Preview.exe copy /Y build\Release\LexiDX9Preview.exe dist\
xcopy Lexi dist\Lexi\ /E /I /Y >nul
if errorlevel 1 exit /b 1
copy /Y start_grammar.bat dist\ || exit /b 1
echo Built dist\Lexi.asi and dist\LexiPreview.exe
