#ifndef SCOREBOARD_MODE_H
#define SCOREBOARD_MODE_H

#include "IDisplayMode.h"
#include "ScoreEvents.h"
#include "ScoreboardEffects.h"
#include "../display/IDisplay.h"
#include "../time/TimeService.h"
#include "../util/Colors.h"
#include "../app/Config.h"

class ScoreboardMode : public IDisplayMode {
public:
    ScoreboardMode(IDisplay* display, TimeService* timeService);

    void init() override;
    void update() override;
    void cleanup() override;
    uint16_t frameDelayMs() const override { return 1; }

    // Score setters. Every change goes through applyScore() so effects can react.
    void setPointsLeft(int pts);
    void setPointsRight(int pts);
    void setSetsLeft(int sets);
    void setSetsRight(int sets);
    void setTeamLeftServes(bool serves);

    int getPointsLeft() const { return score_.pl; }
    int getPointsRight() const { return score_.pr; }
    int getSetsLeft() const { return score_.sl; }
    int getSetsRight() const { return score_.sr; }
    bool getTeamLeftServes() const { return score_.leftServes; }

    void updateScore(const char* packet);
    void updateScrollingText(const char* packet);
    void startTimeout();

    // Effects on (default) or off (plain scoreboard).
    void setEffectsEnabled(bool enabled);
    bool effectsEnabled() const { return effectsEnabled_; }
    // Play a scripted sequence of all effects, then restore the real score.
    void startDemo();

    char* getScrollingText() { return scrollingText_; }

private:
    enum class Overlay : uint8_t { None, SetLeft, SetRight, WinLeft, WinRight };

    void applyScore(const ScoreState& next);
    void react(ScoreEvent event, const ScoreState& prev, const ScoreState& next);
    bool fx() const { return effectsEnabled_ || demoStep_ > 0; }
    void runDemo(unsigned long now);

    void drawBorder(unsigned long now, uint16_t color);
    void drawStreakFlames(bool left);
    void showScore(unsigned long now);
    void showServeBall(unsigned long now);
    void showTime();
    void showScrollingText(unsigned long now);
    void showPressureBanner(unsigned long now, bool match);
    void showTimeout(unsigned long now);
    void showOverlay(unsigned long now);

    // Draws text char by char, so every glyph can get its own colour and the
    // spacing can be tightened. hueStep > 0 paints a rainbow, else uses color.
    void drawSpaced(const char* text, int16_t x, int16_t y, uint8_t size, int16_t advance,
                    uint16_t color, uint8_t baseHue = 0, uint8_t hueStep = 0);

    IDisplay* display_;
    TimeService* timeService_;
    ScoreboardEffects effects_;

    ScoreState score_;
    char scrollingText_[100];
    float scrollX_;
    float bannerScrollX_;

    unsigned long timeoutStart_;
    bool timeoutOn_;

    bool effectsEnabled_;
    unsigned long lastFrameMs_;
    unsigned long frameDtMs_;

    // Point flash
    int8_t flashSide_;           // -1 none, 0 left, 1 right
    unsigned long flashStart_;
    // Set number pulse after a set is won
    int8_t setPulseSide_;
    unsigned long setPulseUntil_;
    // Serve ball flight
    float ballX_, ballY_;        // last drawn position
    float ballFromX_, ballFromY_;
    unsigned long ballFlightStart_;
    bool ballFlying_;
    // Scoring streak
    int8_t streakSide_;
    uint8_t streakCount_;
    // Big celebration banner
    Overlay overlay_;
    unsigned long overlayStart_;
    unsigned long overlayUntil_;

    // Demo
    uint8_t demoStep_;           // 0 = not running
    unsigned long demoNextMs_;
    ScoreState demoSaved_;
};

#endif // SCOREBOARD_MODE_H
