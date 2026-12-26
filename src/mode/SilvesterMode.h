#ifndef SILVESTER_MODE_H
#define SILVESTER_MODE_H

#include "IDisplayMode.h"
#include "NewYearCountdown.h"
#include "../display/IDisplay.h"
#include "../time/TimeService.h"

// New Year's Eve: fireworks above the Brandenburg Gate and a cheering crowd.
// Counts down to midnight on 31 December and celebrates the new year. On other
// days it rehearses that every five minutes. A lucky pig, a bottle of champagne
// and the butler with the tiger rug take turns passing through.
class SilvesterMode : public IDisplayMode {
public:
    SilvesterMode(IDisplay* display, TimeService* timeService);

    void init() override;
    void update() override;
    void cleanup() override;
    uint16_t frameDelayMs() const override { return 20; }

private:
#ifdef ESP32
    static constexpr uint8_t FIREWORKS = 10;
#else
    static constexpr uint8_t FIREWORKS = 6;
#endif

    enum class Shell : uint8_t { Peony, Ring, Willow, Crackle, TwoTone, Palm, Heart, Count };

    // The sparks are calculated from the seed and need no memory of their own.
    struct Firework {
        int16_t x, y;          // where it bursts
        int16_t fromX, fromY;  // where the rocket starts
        int32_t ageMs;         // negative while the rocket rises
        uint16_t seed;
        uint8_t radius, hue;
        Shell shell;
        bool active;
    };

    enum class Scene : uint8_t { None, Pig, Champagne, Butler };

    float wave(uint32_t periodMs, float phase = 0) const;
    float sine(uint8_t angle) const { return sin_[angle & 63] * (1.0f / 127); }
    float cosine(uint8_t angle) const { return sine(angle + 16); }

    void readClock(uint32_t dtMs);
    bool counting() const;
    bool celebrating() const { return moment_.after != NewYearCountdown::NONE; }
    bool headline() const;

    Firework* launch(int16_t x, int16_t y);
    void salute();
    void updateFireworks(uint32_t dtMs);
    void drawRocket(const Firework& f);
    void drawBurst(const Firework& f);
    uint16_t lit(uint16_t base) const;

    void drawCity();
    void drawCrowd();
    void drawClock();
    void drawTimeLeft();
    void drawCountdown();
    void drawHeadline();

    void startScene();
    void endScene();
    void updateScene(uint32_t dtMs);
    void drawPig();
    void drawChampagne();
    void drawGlass(int16_t x, int16_t y, float full);
    void drawButler();

    void drawPoint(int16_t x, int16_t y, uint16_t color);
    void drawBox(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawSprite(const char* const* rows, uint8_t w, uint8_t h,
                    int16_t x, int16_t y, bool mirror = false, uint8_t level = 255);
    void drawText(const char* text, int16_t x, int16_t y, uint8_t size, uint16_t color);
    void drawLabel(const char* text, uint16_t color);

    IDisplay* display_;
    TimeService* timeService_;

    bool initialized_ = false;
    uint32_t lastUpdateMs_ = 0;
    uint32_t sceneMs_ = 0;
    int8_t sin_[64];

    NewYearCountdown moment_;
    uint8_t hour_ = 0, minute_ = 0, second_ = 0;
    uint32_t secondMs_ = 0;  // time since the second changed
    bool celebrated_ = false;

    Firework fireworks_[FIREWORKS];
    uint32_t launchWaitMs_ = 0;
    uint16_t glowColor_ = 0;  // light of the last burst on the city
    uint16_t glowMs_ = 0;

    Scene scene_ = Scene::None;
    Scene nextScene_ = Scene::Pig;
    uint32_t sceneWaitMs_ = 0;
    uint32_t sceneAgeMs_ = 0;
    bool corkGone_ = false;
};

#endif // SILVESTER_MODE_H
