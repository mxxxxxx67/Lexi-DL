# v0.5.1 — DL-R1 client profile hotfix

- Replaced the previous RC4-4 exact hash and PE timestamp with the newly uploaded DL-R1 profile after static comparison. No native offset changes or safety-check bypass.
- Added distinct configuration, disk hash read failure, and mismatch messages.
- Retained the corrected Hunspell CMake selection. Native activation remains disabled by default.

# v0.5.1

- Inspected the uploaded x86 samp.dll, pinned its hash, metadata and 9 runtime function signatures.
- Added SDK layout assertions, a read-only static verification utility and compatibility report.
- Corrected message submission to the stock ProcessInput dispatcher using the verified edit-box setter/getter; preserves draft if readback fails.
- Deferred submission until after the ImGui render call.
- Runtime remains disabled by default. Six portable suites passed; Windows compilation and real-client validation remain outstanding.

# v0.5.0

- Bundled user-supplied BlastHack SAMP-API multiver SDK (MIT), 0.3.DL-1 definitions.
- Added opt-in native ASI target, SDK-based draw and device hooks, native buffer snapshots, native input dispatch, DirectX 9/ImGui editor, conservative 128-byte native validation, and stock-chat toggle.
- Added portable native-feed overlap and payload validation tests (14 checks).
- Preserved v0.4 source, tests, overlay and experimental standalone renderer.
- Windows native target uncompiled and untested; exact compatible samp.dll not available. See NATIVE_GUIDE.md and FEATURE_STATUS.md.
