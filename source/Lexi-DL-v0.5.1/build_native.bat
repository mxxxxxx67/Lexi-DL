@echo off
setlocal
cd /d "%~dp0"
if not defined VCPKG_ROOT (
  echo Set VCPKG_ROOT and install sqlite3:x86-windows-static hunspell:x86-windows-static minhook:x86-windows-static
  exit /b 1
)
if not defined LEXI_IMGUI_DIR (
  echo Set LEXI_IMGUI_DIR to your Dear ImGui source checkout.
  exit /b 1
)
cmake -S . -B build-native -A Win32 "-DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x86-windows-static "-DLEXI_IMGUI_DIR=%LEXI_IMGUI_DIR%" -DLEXI_BUILD_NATIVE=ON || exit /b 1
cmake --build build-native --config Release || exit /b 1
ctest --test-dir build-native -C Release --output-on-failure || exit /b 1
if not exist dist-native mkdir dist-native
copy /Y build-native\Release\LexiNative.asi dist-native\ || exit /b 1
xcopy Lexi dist-native\Lexi\ /E /I /Y >nul || exit /b 1
copy /Y start_grammar.bat dist-native\ || exit /b 1
copy /Y NATIVE_GUIDE.md dist-native\ || exit /b 1
copy /Y CLIENT_COMPATIBILITY.md dist-native\ || exit /b 1
echo Native experimental build is in dist-native. Do not install alongside Lexi.asi.
