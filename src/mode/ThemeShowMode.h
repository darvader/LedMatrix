#ifndef THEME_SHOW_MODE_H
#define THEME_SHOW_MODE_H

#include "IDisplayMode.h"

// Plays several modes one after the other, each for its own time, in a loop.
// It borrows the modes from the application and does not own them. That is safe
// because only one mode is active at a time.
class ThemeShowMode : public IDisplayMode {
public:
    // Themes play in the order in which they were added.
    void addTheme(IDisplayMode* mode, uint32_t durationMs);

    void init() override;
    void update() override;
    void cleanup() override;
    uint16_t frameDelayMs() const override;

private:
    static constexpr uint8_t MAX_THEMES = 8;

    struct Theme {
        IDisplayMode* mode;
        uint32_t durationMs;
    };

    Theme themes_[MAX_THEMES] = {};
    uint8_t count_ = 0;
    uint8_t current_ = 0;
    bool running_ = false;
    uint32_t startedMs_ = 0;
};

#endif // THEME_SHOW_MODE_H
