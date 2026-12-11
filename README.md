# Lexi-DL

Lexi-DL is a C++ writing assistant for **SA-MP 0.3.DL** roleplay chat. It helps you correct, complete, and rewrite messages without stripping command prefixes or protected arguments such as a PM recipient. You review the draft and choose when to send it.

For example, `/dep Please let me know when you reach the depot.` selects **Radio** mode in Auto and keeps the `/dep` prefix when rewritten. The **PM** tab filters incoming chat only; selecting it does not send a plain draft privately.

## Current status

The experimental native overlay is developed on `lexi-source-migration`. The [Windows x86 reference build](https://github.com/mxxxxxx67/Lexi-DL/actions/runs/48740536596) compiled, passed automated tests, and produced a test package. **That is not in-game validation.** In the last live shortcut check, both T and F6 opened stock chat instead of Lexi.

## Build or test

- [Native setup and private-server test checklist](source/Lexi-DL-v0.5.1/NATIVE_GUIDE.md)
- [Windows x86 builds on the development branch](https://github.com/mxxxxxx67/Lexi-DL/actions?query=branch%3Alexi-source-migration)
- [Development backlog and known limitations](source/Lexi-DL-v0.5.1/BACKLOG.md)

Native mode is off by default. Use a separate, permitted test installation with the exact supported client before enabling it. When reporting a live result, include the build commit and distinguish what actually happened in-game from what passed in CI.
