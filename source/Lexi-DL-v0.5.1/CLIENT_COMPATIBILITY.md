# Supplied client — static compatibility report

The user supplied `samp.dll` (1,466,368 bytes). It was read and disassembled without executing it. The original DLL is not redistributed in this archive.

- File format: PE32 x86 DLL, five sections; preferred image base `0x10000000`.
- PE build timestamp: 2018-01-25 19:34:08 UTC (header field, not an authenticated release date).
- Image size `0x2BE000`; entry point RVA `0xFDB60`.
- Embedded version strings: `0.3.DL-R1` and `SA-MP 0.3.DL-R1`. The SDK is labeled `0.3.DL-1`; the inspected offsets and relevant behavior align. No trusted official reference hash was available, so this does not establish exact official distribution identity or validate the DLL's security.
- SHA-256: `bccdb297464bd382625635be25585df07a8fa6668bc0015650708e3eb4ffcd4b`.

## Profile change

The earlier RC4-4 file and this DL-R1 file have equal file size, identical section layouts, image size and entry RVA, but different timestamps and SHA-256 hashes. All nine runtime prefixes and all five global slots match the earlier profile. The inspected ProcessInput code differs at two immediate string-address bytes only; both point to an empty string in their respective files. This evidence supports a profile-only update, not a guarantee of runtime compatibility. The previous file is deliberately no longer approved by this build.

## Static evidence

| Symbol | RVA | Evidence |
|---|---:|---|
| CChat::Draw | 0x67870 | Chat scrollbar at object +0x11E; references native input global and +0x14E0 enabled flag; invokes native sprite rendering. |
| CChat::OnLostDevice | 0x66C10 | Releases and nulls three render-resource pointers. |
| CChat::OnResetDevice | 0x67C40 | Reinitializes corresponding chat render resources. |
| CInput::Send | 0x69340 | Called from server-command branches of ProcessInput, not from the default plain-chat branch. |
| CInput::ProcessInput | 0x69410 | Reads native edit box, copies at most 128 bytes, calls AddRecall, branches on slash, invokes default or registered command handlers, then clears edit box. |
| CGame::SetCursorMode | 0xA0530 | Mode-dependent game-control routine; called by native CInput::Close with mode 0. |
| CGame::IsMenuVisible | 0xA0760 | Tests GTA menu state, returns a Boolean. |
| Edit box SetText helper | 0x85000 | Identified from CInput::RecallUp/Down and ProcessInput's clearing operation; takes ANSI text pointer and Boolean flag. |
| Edit box GetText helper | 0x850D0 | Identified from ProcessInput/RecallUp; returns ANSI text buffer. |

The five SDK global slots for CChat, CInput, CDialog, CScoreboard and CGame are in the writable, mapped .data section and referenced by the client code. The full check output is in CLIENT_VERIFICATION.txt. Nine code prefixes were checked against the PE relocation table: none overlap HIGHLOW relocation entries. These fingerprints are derived from this exact uploaded file, not independent official signatures.

The C++ source now asserts selected SDK x86 packed offsets and compares the loaded function bytes before installing hooks. `NativeEnabled=0` stays the default. Even changing the config hash cannot activate a different binary; the expected fingerprint is compiled into the source. Existing hooks by other mods can cause activation to refuse. No anti-cheat bypass or direct network-packet construction has been added.

## Submission fix

In v0.5, the native front end called CInput::Send directly for every message. This is incorrect for ordinary chat and registered local commands. In v0.5.1, an explicit user submission is queued until after ImGui rendering. The code verifies that native input is available and empty, writes the accepted ANSI draft through the client's edit-box setter, checks exact readback, then calls the full CInput::ProcessInput dispatcher. Drafts are retained on detected failure. Actual dispatch and server acceptance still require runtime testing.

## Validation boundaries

Static checks: 17/17; modified and truncated copies rejected. Portable C++ CTest suites: 6/6. Windows/x86 compilation, live object layouts, native hook lifecycle, Direct3D rendering, actual chat/command submission and crash recovery have not been verified. No compiled ASI is included. The feature audit remains applicable; unported UI features are still outstanding.
