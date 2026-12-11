# Native alpha setup and verification

## SDK evidence

Source archive commit `6d4db99ab41f19d1a6a7c6cd48f5878bd1e14b62` (archive dated 2024-04-12). Original MIT license in `third_party/SAMP-API/LICENSE`. Relevant version namespace is `sampapi::v03dl`. Exact files in `src/sampapi/0.3.DL-1` establish `CChat::Draw` (RVA 0x67870), `OnLostDevice` (0x66C10), `OnResetDevice` (0x67C40), `CInput::ProcessInput` (0x69410) and cursor methods. The headers expose the 100-entry chat buffer, prefix/text colors, timestamps, Direct3D device and 129-byte native input buffer. SDK functions still depend on build-specific RVAs. The uploaded binary is now pinned by SHA-256 and 9 relocation-independent function signatures. See CLIENT_COMPATIBILITY.md. The newly supplied DLL contains the 0.3.DL-R1 version string. This is not independent authentication of the distribution. Static analysis found matching code and offsets; live compatibility remains unverified.

## Build (Windows x86)

1. Install Visual Studio 2022 Build Tools, Desktop development with C++, and CMake. Install vcpkg and acquire a local Dear ImGui source checkout (1.90 or newer). The SDK is already bundled.
2. In a Developer Command Prompt, set `VCPKG_ROOT` and `LEXI_IMGUI_DIR` to the appropriate local directories. Run `%VCPKG_ROOT%\vcpkg.exe install sqlite3:x86-windows-static hunspell:x86-windows-static minhook:x86-windows-static`.
3. Run `build_native.bat`. If successful, use `dist-native\LexiNative.asi` and `dist-native\Lexi\`. Windows toolchain compatibility is not verified here. A build error should be reported with the full compiler output.
4. Use a separate GTA test installation with a permitted ASI loader. Do not install the legacy Lexi.asi simultaneously. Keep the game and server rules in mind: the native alpha modifies chat rendering and uses normal native input routines; it does not alter anti-cheat or network packets.
5. Verify your local `samp.dll` using PowerShell `Get-FileHash .\samp.dll -Algorithm SHA256` and compare to `CLIENT_COMPATIBILITY.md`. Optional diagnostic: `python tools/verify_client.py path\to\samp.dll` from the source directory. The supplied hash is preconfigured; **do not replace it with another hash**. Set `NativeEnabled=1` only in a permitted private test installation. Runtime activation also checks PE metadata, loaded function prefixes and mapped global slots. Leave the default disabled until you are ready to test.
6. Start GTA on a private/test server first. Inspect `Lexi\native.log`. F8 should toggle stock chat (does not hot-unload or remove hooks); T/F6/F9 open the editor when compatible, Esc closes. Enter or Send explicitly submits one line via `CInput::ProcessInput`; no ghost text or unaccepted suggestions are sent. Maximum 128 encoded ANSI bytes. The stock edit box must be empty and its round-trip ANSI text must match before the dispatcher is invoked. No automated multi-message sending. Use the stock chat if the native alpha fails. Exit GTA before removing or replacing the ASI.
7. For LanguageTool use the existing start_grammar.bat and the separately installed Java and LanguageTool distribution. AI is optional and only invoked via explicit confirmation; local models require a compatible localhost endpoint. Do not use remote AI with private chat unless authorized.

## T-key hotfix: first in-game check

Use the commit ID in `BUILD_COMMIT.txt` when reporting a result. The native package still ships disabled by default. After the opt-in and matching-DLL checks above, wait for Lexi's chat panel in normal gameplay, then:
1. Tap T once. Lexi should open with no leading “t” and no stock edit box. Hold T to check repeats, release it, then type a word containing t to confirm normal input.
2. Press Esc, check that game controls return, and try F6 and F9 separately. Use F8 to restore stock chat and confirm T opens the stock box; close it before switching back.
3. Repeat after alt-tab, and check that an active scoreboard, pause menu, or server dialog keeps its own input. On a permitted private server, send one harmless test line and confirm it appears only once.

If T still opens stock chat, note whether the Lexi panel is visible and F6 works with stock chat closed. Share only the startup and shortcut lines from `Lexi/native.log`, especially any `passed to stock` reason. Replacing the bundle may overwrite an opted-in `Lexi.ini` with the default `NativeEnabled=0` file. A missing log can also mean the ASI loader never ran the plugin. The shortcut logger does not record key streams or chat text.

### Feed privacy

**Hide incoming PMs** hides the PM tab and messages Lexi recognizes as PMs in its own feed. It does not hide drafts, AI context/results, or stock chat, and does not change archiving. The checkbox lasts for this session; the `Streamer` INI setting supplies the startup value. This is not a screen-share privacy mode.

## Acceptance testing (not performed by CI)

- Check stock behavior with NativeEnabled=0, missing/incorrect hash, and F8. Confirm no native hook activation without approval.
- Test title screen, loading, reconnect, native dialog/password, scoreboard, pause menu, alt-tab, resolution changes, device lost/reset, quitting and another DirectX mod. Check camera/game controls restore after editor closes. If there is a crash, remove the ASI with the game closed.
- Compare native feed against stock for timestamps, prefix/text colors, order, duplicates, long messages, UTF-8/ANSI and rolling buffer overflow. Snapshot polling may miss bursts beyond 100 entries or indistinguishable duplicate lines. Embedded color codes and server-specific channel parsing need validation.
- Verify normal text and registered/local/server commands against a test server; static analysis identifies the dispatcher, but actual command dispatch has not been exercised. Check 128-byte and unrepresentable-character rejection, multiline rejection, one user action per send, and no ghost leakage.
- Test inline ghost at the end and mid-line word boundaries, selection/dragging, cursor movement, key conflicts, typo underlines, grammar corrections with a live LanguageTool instance, stale requests and context menu. Prediction inside an existing word is intentionally limited. IME, combining characters, RTL and full Unicode shaping are not complete.
- Validate AI consent, failure recovery, protected command prefix, and manual review. Validate frame rate and shader/device-state interactions; the render hook assumes CChat::Draw executes in a suitable Direct3D scene and thread. This is not yet verified.

## Scope

Native alpha uses SDK buffer snapshots and a Draw detour instead of chatlog polling, normal CInput::ProcessInput, game cursor mode for editor input, and ImGui drawing within the game. F8 bypasses the detour's replacement renderer; stock chat is not patched to an off mode. Stock rendering is also used when initialization, device, menu or input checks fail where detectable. C++ exception recovery is not a guarantee against native access violations or all crashes. No hot unload supported. Existing source for advanced overlay features is retained, but not all of that UI has been ported. See FEATURE_STATUS.md.

## v0.5.1 dispatch details

Native Send is a server-command branch, not a universal input routine. The custom editor now hands one explicit draft to the native DXUT edit-box text setter and validates its readback. It then calls `CInput::ProcessInput` after ImGui rendering. This retains the ordinary-chat/default-handler and local-command branches, as shown by disassembly, without manually sending packets. Check plain chat, a harmless local command, and a permitted server command separately.
