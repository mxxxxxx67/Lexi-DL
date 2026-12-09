#pragma once
#include <algorithm>
#include <string>
#include <string_view>

namespace lexi {
// Display only: feed selection, writing mode, and this label never change the draft or its routing.
inline std::string native_composer_hint(std::string_view draft) {
    const auto first = draft.find_first_not_of(" \t\r\n");
    if (first == draft.npos) return "No draft";
    if (draft[first] != '/') return "Plain chat";
    if (first != 0) return "Draft has spaces before its command";
    const auto end = draft.find_first_of(" \t\r\n");
    const auto command = draft.substr(0, end);
    if (command.size() == 1) return "Incomplete command";
    std::string hint = "Draft command: ";
    hint += command.substr(0, 32);
    if (command.size() > 32) hint += "...";
    const bool pm = command.size() == 3 && (command[1] == 'p' || command[1] == 'P') &&
                    (command[2] == 'm' || command[2] == 'M');
    if (pm && end != draft.npos) {
        const auto a = draft.find_first_not_of(" \t", end);
        if (a != draft.npos) {
            const auto recipient = draft.substr(a, draft.find_first_of(" \t\r\n", a) - a);
            if (!recipient.empty() && recipient.size() <= 10 &&
                std::all_of(recipient.begin(), recipient.end(), [](char c) { return c >= '0' && c <= '9'; })) {
                hint += ' ';
                hint += recipient;
            }
        }
    }
    return hint;
}
} // namespace lexi
