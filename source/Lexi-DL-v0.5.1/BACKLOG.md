# Lexi-DL development backlog

Develop on `lexi-source-migration`. Keep `main` stable. Passing Windows x86 CI means the package compiled and the automated suites passed; it does not establish compatibility in a live game.

| ID | Priority | Item | Status / acceptance |
|---|---|---|---|
| DL-01 | P0 | T opens stock chat instead of Lexi | Candidate input-routing patch: [Windows x86 CI passed all seven suites at `3cc6119`](https://github.com/mxxxxxx67/Lexi-DL/actions/runs/47625466769). Live test: both T and F6 opened stock chat. Check native opt-in and startup before assuming message interception is at fault. Check first T, held T, later typing of T, F6/F9, Esc, F8, dialogs, scoreboard, pause and alt-tab. |
| DL-02 | P0 | Native editor and submission | Verify clean startup and cursor restoration, one explicit send for plain text and permitted commands, draft retention and no ghost text leakage. |
| DL-02a | P1 | Restore a draft after history browse | Open: Up replaces the composer; Down past the newest entry clears it. Save text and selection on first Up. With an unfinished /dep draft and one prior submission, Up then Down must restore the exact text, caret and selection. Browsing or restoring must not send. |
| DL-02b | P1 | Start a PM without replacing an unsent draft | Open: Prepare PM replaces the composer, though Ctrl+Z can recover it in-session. For PM 42, an empty draft becomes `/pm 42 `; a nonempty draft stays intact unless the user explicitly replaces it. Offer an empty slot or a keep/replace choice, and never send automatically. Inactive slots are session-only; all-slot persistence is separate. |
| DL-03 | P0 | Reproducible test packages | CI builds the triggering commit and bundles the ASI, data, setup guide and commit ID. Keep exact client checks and native opt-in. |
| DL-04 | P1 | Grammar correction | Existing offline and optional LanguageTool paths. Standalone “your welcome” now has protected-prefix and valid-possessive regression tests. Add quoted-dialogue lint coverage; make each suggested edit independently reviewable. |
| DL-05 | P1 | Ghost-text prediction | Protected spans and sentence breaks now suppress misleading ghosts. Verify partial acceptance, caret movement, ranking, and mid-line editing; never send unaccepted text. |
| DL-06 | P1 | Contextual synonyms and vocabulary | Common senses now use adjacent words, explain the match, and preserve casing and command arguments. Expand the offline vocabulary and verify register in context. |
| DL-07 | P1 | Rephrasing | Radio Auto recognizes department aliases. Radio and Professional preserve “right now” in both status and urgent requests. RP and C2 rewrites preserve objects after “around” rather than expanding those phrases. Next RP check: improve narration outside quotes without changing the literal quotation (e.g. the words on a sign). Preserve intent and command syntax. |
| DL-08 | P2 | Translation | Existing opt-in AI task. Incoming: translate only the selected line, never the unrelated draft, and show original and translation together. Outgoing: translate only the editable body to the selected language and preserve the exact command prefix/arguments. Use a stub provider for both tests. Require explicit confirmation before remote processing; never auto-send. |
| DL-09 | P2 | Runtime edge cases | Investigate duplicate feed lines, DX9 reset/device loss, Unicode/IME and 128-byte ANSI limits separately; do not weaken the pinned DLL checks. |
| DL-10 | P1 | In-game overlay redesign | Compact charcoal and lavender HUD, composer with real encoded-byte budget, secondary tools grouped. Check small resolutions, draft recall (DL-02a), PM preparation (DL-02b), privacy controls and explicit sending in-game. PM filter + bare text shows Plain chat; All filter + /pm 42 shows its draft command; switching filters never edits text; /dep keeps its prefix after rewrite. With synthetic public and PM rows, Hide incoming PMs hides the PM tab and rows Lexi classifies as PM, not the public row, composer, or AI panels. Verify the UI toggle resets to the configured INI value on restart. |

### DL-08 acceptance: outgoing translation that cannot be sent

- Check the exact candidate (protected prefix and arguments plus translated body) using the same lossless code-page conversion, single-line rule and 128-byte budget as native Send. If the result cannot be sent, keep the current draft and preview intact, explain why, and offer Copy and Dismiss without offering Apply.
- Use a stub provider: `/pm 42 ` (seven ASCII bytes) plus a 121-byte ASCII body can be applied; a 122-byte body must remain preview-only. For a Windows-1252 fixture, a Japanese result must remain copyable as Unicode without replacing the draft. Check preview glyph rendering separately from copy and send support.
- A stale result cannot change an edited draft. A valid result still requires a deliberate Apply and a separate Send. Test selected-line-only input for incoming translation, and do not send other players' chat to a provider without explicit opt-in.

Record the exact package commit and live test result here (or in a linked issue) before marking runtime work complete.
