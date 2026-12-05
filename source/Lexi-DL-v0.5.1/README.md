# Lexi DL v0.5.1 — experimental native integration

The bundled BlastHack SAMP-API multiver archive supplied by the user contains **0.3.DL-1** headers and wrappers. Lexi now has a separate experimental native ASI target (`LexiNative.asi`) using those definitions and a Direct3D 9/ImGui chat renderer. The v0.4 overlay, standalone preview, language engines, tests and data are retained as separate targets. Do not load both ASIs at the same time.

**No compiled Windows binary is included. The earlier profile was compiled and loaded on the user’s Windows machine; this revised profile has not yet been compiled or run on Windows. The supplied samp.dll passed 17 static checks and is now pinned by SHA-256 and function fingerprints. Its embedded version string is 0.3.DL-R1; the SDK offsets agree with the inspected code, but this does not certify the official release identity.** The Linux portable checks are not evidence of game compatibility. See [NATIVE_GUIDE.md](NATIVE_GUIDE.md) for exact activation, dependencies, limitations and validation steps, and [README_V04_OVERLAY.md](README_V04_OVERLAY.md) for the preserved overlay. `FEATURE_STATUS.md` now distinguishes the two interfaces.

## Build

On Windows, use Visual Studio 2022 (Desktop development with C++), CMake, vcpkg and a local Dear ImGui source checkout (1.90+). Install the x86 static SQLite, Hunspell and MinHook packages, set `VCPKG_ROOT` and `LEXI_IMGUI_DIR`, and run `build_native.bat`. This produces the experimental native target if the build succeeds. `build_windows.bat` is the existing overlay build. Neither is a tested installer.

Portable test command on a system with SQLite development headers: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build && ctest --test-dir build -V`.

## Client validation

See `CLIENT_COMPATIBILITY.md` for static evidence and the corrected native dispatcher. `tools/verify_client.py` is an optional read-only Python 3 diagnostic, not a runtime dependency. `NativeEnabled=0` remains the default; only enable on a permitted test installation after compiling the ASI.
