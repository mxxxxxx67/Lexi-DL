#include "native_chat_open.hpp"
#include "native_composer_hint.hpp"
#include <cstdlib>
#include <iostream>

using lexi::ChatOpenGesture;
int main() {
    auto check = [](bool ok, const char* label) {
        if (!ok) { std::cerr << label << '\n'; std::exit(1); }
    };
    using lexi::native_composer_hint;
    check(native_composer_hint("hello") == "Plain chat", "bare draft never implies PM");
    check(native_composer_hint("/pm 42 sample text") == "Draft command: /pm 42", "PM shows the numeric recipient only");
    check(native_composer_hint("/PM\t42 sample text") == "Draft command: /PM 42", "PM preview preserves command casing");
    check(native_composer_hint("/pm private text") == "Draft command: /pm", "PM preview does not echo nonnumeric text");
    check(native_composer_hint("/dep A-12 ready") == "Draft command: /dep", "department command is distinct from feed filter");
    check(native_composer_hint(" /dep A-12 ready") == "Draft has spaces before its command", "leading spaces do not imply command routing");
    check(native_composer_hint("/") == "Incomplete command", "unfinished commands are distinguished");
    check(native_composer_hint("  ") == "No draft", "blank draft");
    ChatOpenGesture gesture;
    constexpr unsigned t = 'T', f6 = 0x75;
    check(!gesture.down(t, false, false, false), "disabled or modal passes through");
    check(!gesture.down(t, false, true, false), "failed open passes through");
    check(!gesture.down(t, true, true, true), "an unowned repeat never opens");
    check(gesture.down(t, false, true, true), "successful T press is consumed");
    check(gesture.down(t, true, false, false), "owned repeat is consumed after close");
    check(!gesture.down(f6, true, false, false), "unrelated repeat passes through");
    check(!gesture.up(f6), "unrelated key-up is ignored");
    check(gesture.up(t), "matching key-up is consumed");
    check(!gesture.down(t, true, true, true), "repeat after release is not owned");
    check(gesture.down(f6, false, true, true), "alternate shortcut opens Lexi");
    check(gesture.down(t, false, true, true), "different shortcut can be held independently");
    check(gesture.up(t), "releasing T preserves the alternate key state");
    check(gesture.down(f6, true, false, false), "alternate repeat remains owned");
    gesture.reset();
    check(!gesture.up(f6), "focus loss clears ownership");
    check(gesture.down(t, false, true, true), "fresh T opens after refocus");
    check(!gesture.down(t, false, false, false), "a new initial press resets stale ownership");
    check(!gesture.up(t), "key-up passes through after an unsuccessful fresh press");
}
