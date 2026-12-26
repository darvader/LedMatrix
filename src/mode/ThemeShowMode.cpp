#include "ThemeShowMode.h"

void ThemeShowMode::addTheme(IDisplayMode* mode, uint32_t durationMs) {
    if (mode == nullptr || count_ == MAX_THEMES) return;
    themes_[count_++] = {mode, durationMs};
}

void ThemeShowMode::init() {
    if (count_ == 0) return;
    current_ = 0;
    startedMs_ = static_cast<uint32_t>(millis());
    themes_[current_].mode->init();
    running_ = true;
}

void ThemeShowMode::update() {
    if (!running_) init();
    if (!running_) return;

    const uint32_t now = static_cast<uint32_t>(millis());
    if (now - startedMs_ >= themes_[current_].durationMs) {
        // Free the old theme first: heap is too scarce for two at a time.
        themes_[current_].mode->cleanup();
        current_ = (current_ + 1) % count_;
        startedMs_ = now;
        themes_[current_].mode->init();
    }
    themes_[current_].mode->update();
}

void ThemeShowMode::cleanup() {
    if (running_) themes_[current_].mode->cleanup();
    running_ = false;
}

uint16_t ThemeShowMode::frameDelayMs() const {
    return running_ ? themes_[current_].mode->frameDelayMs() : 20;
}
