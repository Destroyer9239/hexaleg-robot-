#pragma once
#include <stdint.h>

// Pure debouncer, separately testable without GPIO or wall-clock sleeps.
class WalkButton {
public:
    explicit WalkButton(uint32_t debounceMs) : debounceMs_(debounceMs) {}
    bool update(bool pressed, uint32_t now) {
        if (pressed != raw_) { raw_ = pressed; changedAt_ = now; }
        if (stable_ != raw_ && uint32_t(now - changedAt_) >= debounceMs_) {
            stable_ = raw_;
            return true;
        }
        return false;
    }
    bool pressed() const { return stable_; }
private:
    uint32_t debounceMs_, changedAt_ = 0;
    bool raw_ = false, stable_ = false;
};
