# Feature audit — v0.5.1

All statuses below describe source code, not verified Windows behavior.

| Area | Native alpha | Legacy v0.4 overlay |
|---|---|---|
| Native SDK integration | DL-1 wrappers and Draw/lost/reset detours, pinned to supplied DLL, static evidence only | Not used |
| Incoming chat | Native rolling buffer snapshots, prefix/text colors, timestamps | Chat log |
| Submission | Explicit CInput::ProcessInput via native edit-box setter/getter, 128 ANSI bytes, rejects multiline; source only | Manual native handoff |
| Editor | Custom ImGui glyph rendering, mid-line ghost at word boundary, colored issue underlines, partial acceptance, undo/redo, selection and clipboard | RichEdit; end-of-line ghost |
| Grammar | Local rules + optional asynchronous LanguageTool | Local rules + optional LanguageTool |
| Writing | Autocorrect, rewrite modes, auto detect, command completion, synonym menu, custom dictionary data | Retained |
| AI | Optional local/remote requests with explicit consent; single selected message context; manual application | Retained |
| Chat UI | Tabs, counters, search, session-only bookmarks, name/PM context actions, fading, PM hiding, keyword color | Retained |
| Drafts/history | Three in-memory slots, current draft recovery, sent draft recall | More extensive slots, clipboard history |
| Persistence | Optional SQLite recording and learning; no session browser in native UI yet | SQLite replay, exports, profile UI |
| Roles/aliases | Server-specific commands and aliases; basic RP consistency and rewriting | Phrase manager, aliases and profiles |
| Unported UI | Session browser, exports, full theme editor, clipboard history, phrase and abbreviation controls, per-character preferences, robust message splitting, full selectable chat, persistent bookmarks | Existing source retained; some limitations already documented in README_V04_OVERLAY.md |
| Remaining gaps | Verified native rendering/input, reliable duplicate capture, full Unicode shaping, advanced context-aware offline correction, full-corpus semantic search, full character voice learning, proven crash recovery | Windows runtime untested |

No claim that all requested features are completed. Full migration to the new renderer and Windows runtime validation remain necessary.
