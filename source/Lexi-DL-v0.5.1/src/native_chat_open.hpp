#pragma once
#include <array>

namespace lexi {
// A successful shortcut owns just that physical press, not subsequent typing.
// A repeat that started outside Lexi can never open the editor.
class ChatOpenGesture {
    std::array<bool, 256> held_{};
public:
    bool down(unsigned key, bool repeat, bool mayOpen, bool openedSuccessfully) {
        if (key == 0 || key >= held_.size()) return false;
        if (repeat) return held_[key];
        return held_[key] = mayOpen && openedSuccessfully;
    }
    bool up(unsigned key) {
        if (key == 0 || key >= held_.size() || !held_[key]) return false;
        held_[key] = false;
        return true;
    }
    void reset() { held_.fill(false); }
};
}
