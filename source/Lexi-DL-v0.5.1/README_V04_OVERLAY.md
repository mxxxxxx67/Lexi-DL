# Lexi DL v0.4.0 — expanded source prototype

Target: 32-bit SA-MP 0.3.DL / GTA San Andreas on Windows, with a permitted ASI loader. No MoonLoader, CLEO or Python is required. This release retains the v0.3 Win32/RichEdit chat-log-backed overlay, adds a substantially expanded C++ language and persistence engine, and includes a separate experimental DirectX 9/ImGui editor preview. It is **not a complete native chat replacement** and no compiled Windows ASI is supplied. No game-memory offsets, packet interception, anti-cheat bypass, or automatic message sending are implemented.

## Build on Windows

1. Install Visual Studio 2022 Build Tools (Desktop development with C++, Windows SDK), CMake and a local vcpkg installation. Set `VCPKG_ROOT` to its directory.
2. In a Developer Command Prompt run `vcpkg install sqlite3:x86-windows-static hunspell:x86-windows-static` (or use the full path to the vcpkg executable). SQLite is required; Hunspell is optional. Use a fresh build directory if switching toolchains. The build script assumes the static x86 triplet. Dependencies are not vendored in this archive.
3. Optional: obtain a Dear ImGui source checkout (with the Win32 and DX9 backends, recent 1.90+ API) and set `LEXI_IMGUI_DIR` to its root before building. That enables `LexiDX9Preview.exe`, a separate experimental renderer/editor, not a replacement for the overlay.
4. Run `build_windows.bat`. It configures a Win32 build, compiles Release, runs tests, and copies the deliverables into `dist/`. The build has not been executed on Windows by the author of this package.
5. Run `dist/LexiPreview.exe` first. Test with a local sample log specified by `ChatLog` in `dist/Lexi/Lexi.ini`. If you built `LexiDX9Preview.exe`, test it separately; it has no game hooks, no live feed, no external grammar service, and never sends messages.
6. Only after the preview passes the checklist and your server permits chat modifications, use a compatible ASI loader and copy `dist/Lexi.asi` and `dist/Lexi/` to the game directory. Start in windowed or borderless mode. Keep native chat visible until you know the overlay works. The ASI waits for `samp.dll` and a visible GTA window; it has no verified 0.3.DL-specific integration.
7. F9 toggles Lexi's visual feed. Use the client's native chat-visibility control yourself if desired. To revert, exit the game and remove the ASI. Do not hot-unload it while the game is running.

Default chat log: `Documents/GTA San Andreas User Files/SAMP/chatlog.txt`. Override via `ChatLog`. Logs may omit colors or messages; classification is heuristic. No log means no incoming feed. Incoming history is bounded in memory, and the feed renders the latest 400 matching lines.

## Controls

| Action | Control |
|---|---|
| Open overlay | F8 |
| Toggle overlay | F9 |
| Prepare message for manual sending | Enter / Prepare next |
| Multiline | Shift+Enter |
| Return to game | Esc |
| Accept prediction | Tab |
| Accept next predicted word | Ctrl+Right |
| Cycle prediction | Alt+Down |
| Rephrase / grammar check | Ctrl+R / Ctrl+G |
| Focus suggestions | Ctrl+Space |
| Corrections and synonyms | Right-click editor; double-click suggestions |
| Undo / redo | Ctrl+Z / Ctrl+Y |
| Prepared message history | Ctrl+Up / Ctrl+Down |
| Drafts, clipboard, RP phrases, replay, appearance | History menu |
| Player actions | Right-click a recognized feed line |
| Export filtered messages | Export (TXT, JSON, HTML) |

`NativeHandoff=0` (default): copies the validated draft. Open native chat, paste, review and press Enter yourself. `NativeHandoff=1` is an existing experimental F6/Ctrl+V handoff only, never presses Enter, may not work, and must be permitted by the server. No native direct submission is available. Character limit defaults to a conservative 144 UTF-8 bytes; local ANSI code page compatibility is checked.

## Language tools

- Existing dictionary and curated corrections, conservative contextual grammar fixes, RP narration warnings, style suggestions, and ten rule-based rewriting presets. Automatic mode detection recognizes `/me`, `/do`, radio and common OOC/PM commands. Select a mode manually to disable automatic detection; re-enable from History.
- Optional Hunspell C API: when compiled with Hunspell and both `en_US.aff` and `en_US.dic` are in `Lexi/data`, additional spell validation and suggestions are available. Use a licensed English dictionary distribution. The built-in word list remains the fallback. The new symmetric-delete index is a Lexi implementation inspired by SymSpell, not the external SymSpell library; it indexes up to 25,000 ranked words with distance-two candidate verification.
- Optional WordNet: place `data.noun`, `data.verb`, `data.adj`, `data.adv` inside `Lexi/data/wordnet/`. The loader reads synsets and merges candidates with curated synonyms. This does not perform word-sense disambiguation; use the optional AI Synonyms task for context. No WordNet data is distributed with this archive.
- LanguageTool: obtain the official standalone distribution and compatible Java runtime. Run `start_grammar.bat "C:\path\to\LanguageTool"`, keep it on loopback port 8081, and configure `Grammar=1` in the INI. Advanced grammar highlighting is asynchronous with UTF-16 range conversion, protected command arguments, stale-response rejection and local fallback. No live LanguageTool service was tested here.
- Main overlay ghost text remains end-of-visual-line only with a separate suggestion display elsewhere. The experimental DX9 editor uses a separate draft/visual layout with actual inline mid-line ghost text and wrapping, selection, copy, undo/redo and basic local underlines. The portable layout model has tests; the Windows renderer is uncompiled and is not feature-parity with RichEdit (ASCII typed input, limited IME/Unicode rendering and no remote grammar requests).

## Profiles, persistence and privacy

`Learn=1` opts into accepted correction/synonym preferences and up to three preceding words of local context in SQLite, scoped to `ServerProfile` and the selected character profile. `ArchiveChat=1` opts into recording newly received chat lines to SQLite sessions (not the initial historical log tail). Both are off by default. The session browser is in History; replay does not stop collection of live messages. Streamer mode hides recognized PMs in the displayed feed, not all sensitive data, and does not turn off opted-in archiving. The database is not encrypted. Draft files, bookmarks, exports and user dictionary are local plaintext. To clear data, exit Lexi and delete the relevant files, including `lexi.sqlite3` if desired.

Edit `data/profiles.tsv` to map character names to preferred modes. Set `ServerProfile` to a filesystem-safe label such as `Valrise`. Optional overrides in `Lexi/servers/<label>/`: `profiles.tsv`, `aliases.tsv`, `commands.tsv`, `phrase_library.tsv`. These are manual server profiles, not automatic detection of connected server. Commands list uses second column `0` (body follows command) or `1` (one protected recipient argument). Aliases expand only at preparation and are not sent automatically. History offers RP phrase insertion, replay, clipboard history (items copied through Lexi), font-size and opacity adjustments. Full live theme editor, full character-profile editor, and import/export UI for settings are not finished. INI and TSV files can be copied manually.

Keyword alerts: comma-separated `Keywords` plus `Mention`. `SmartFade=1` dims older messages on the main overlay; inline custom color tags can override fading. Tabs display heuristic channel labels and unread counts. Search supports literal text and the existing deliberately restricted regex mode. Player actions depend on recognized dialogue and PM formats; not all player names are clickable.

## Optional AI

OpenAI cloud requests use `OPENAI_API_KEY` from the environment, with the existing consent prompt. API charges are separate from ChatGPT subscription. No cloud request is needed for ordinary spelling and autocomplete. Set `LocalAI=1`, `LocalAIPort=11434`, `LocalAIModel=<your installed model>` for an OpenAI-compatible local inference server (e.g. Ollama, when configured with its compatible endpoint). The local client calls `127.0.0.1/v1/chat/completions`, disables redirects and proxy, and does not require an API key. Local inference software and model weights are not bundled. Both providers require explicit consent; no live requests were tested. Selected chat text is included only if the user enables Include selection. Summaries, translation, suggestions, semantic matching over selected excerpts, tutor, grammar and rewrite remain review-only. No full-corpus semantic index or automatic sending.

## Testing

Portable tests: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build && ctest --test-dir build -V` on a host with SQLite development headers. See `TEST_RESULTS.txt` and `FEATURE_STATUS.md`. Windows checklist is separate. **A real 0.3.DL client, Windows SDK/compiler and a verified native integration interface are still required** before native chat replacement and crash-safe restore can be implemented/validated. Web access was unavailable for researching a version-specific native SDK. Do not infer that the ASI or preview is stable from portable test results.
