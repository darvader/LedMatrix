#ifndef CHRISTMAS_MODE_H
#define CHRISTMAS_MODE_H

#include "IDisplayMode.h"
#include "../display/IDisplay.h"
#include "../time/TimeService.h"

// Clock over a snowy village on Christmas Eve. A decorated tree, a snowman and
// lit houses stand in falling snow, which piles up on the clock. Santa's sleigh,
// a greeting and a toy train take turns passing through.
class ChristmasMode : public IDisplayMode {
public:
    ChristmasMode(IDisplay* display, TimeService* timeService);

    void init() override;
    void update() override;
    void cleanup() override;
    uint16_t frameDelayMs() const override { return 20; }

private:
    // Do not use MATRIX_WIDTH for array sizes in headers: the HUB75 library
    // defines a macro with that name for a single panel (64), so the class would
    // get a different size depending on the include order.
#ifdef ESP32
    static constexpr int16_t SCENE_W = 128;
    static constexpr uint8_t FLAKES = 64;
    static constexpr uint8_t STARS = 26;
    static constexpr uint8_t CAP_W = 53;
#else
    static constexpr int16_t SCENE_W = 64;
    static constexpr uint8_t FLAKES = 24;
    static constexpr uint8_t STARS = 9;
    static constexpr uint8_t CAP_W = 49;
#endif
    static constexpr uint8_t GIFTS = 3;

    struct Flake {
        float x, y, speed, phase;
        uint8_t layer;  // 0 = far, 1 = middle, 2 = near (settles on the clock)
    };

    struct Star {
        int16_t x, y;
        uint16_t period;
        float phase;
    };

    enum class GiftState : uint8_t { Free, Falling, Landed };
    struct Gift {
        float x, y, phase;
        uint32_t restMs;
        uint16_t color;
        GiftState state;
    };

    enum class Scene : uint8_t { None, Santa, Greeting, Train };

    // Sine wave in -1..1 with the given period; stays exact over long run times.
    float wave(uint32_t periodMs, float phase = 0) const;
    uint16_t lightColor(uint8_t index, uint32_t offsetMs) const;

    void drawSky();
    void updateShootingStar(uint32_t dtMs);
    void drawGround();
    void drawHouse(int16_t x, int16_t w, int16_t wallH, int16_t roofH,
                   uint16_t wall, uint8_t seed);
    void drawSmoke();
    void drawTree();
    void drawSnowman();
    void drawGarland();
    void drawClock();

    void resetFlake(Flake& flake, bool anywhere);
    void updateSnow(uint32_t dtMs);
    void drawSnow(uint8_t firstLayer, uint8_t lastLayer);
    bool settleOnClock(const Flake& flake, float previousY);
    void updateCapSlide(uint32_t dtMs);

    void startScene();
    void endScene();
    void updateScene(uint32_t dtMs);
    void drawSanta();
    void drawGreeting();
    void drawTrain();

    void dropGift(float x, float y);
    void updateGifts(uint32_t dtMs);
    void drawGift(int16_t x, int16_t bottomY, uint8_t size, uint16_t color);

    void drawPoint(int16_t x, int16_t y, uint16_t color);
    void drawGlow(int16_t x, int16_t y, uint16_t color);
    void drawSprite(const char* const* rows, uint8_t w, uint8_t h,
                    int16_t x, int16_t y, bool mirror);

    IDisplay* display_;
    TimeService* timeService_;

    bool initialized_ = false;
    uint32_t lastUpdateMs_ = 0;
    uint32_t sceneMs_ = 0;
    float wind_ = 0;

    Flake flakes_[FLAKES];
    Star stars_[STARS];
    Gift gifts_[GIFTS];
    uint8_t ground_[SCENE_W];
    uint8_t hill_[SCENE_W];

    uint8_t cap_[CAP_W];       // snow height per column on top of the clock
    uint16_t capTotal_ = 0;
    int8_t slide_ = -1;        // columns already slid off per side, -1 = resting
    uint32_t slideMs_ = 0;
    uint8_t nextClump_ = 0;

    float shootX_ = 0, shootY_ = 0;
    int8_t shootDir_ = 0;      // 0 = no shooting star
    uint32_t shootWaitMs_ = 0;

    Scene scene_ = Scene::None;
    Scene nextScene_ = Scene::Santa;
    uint32_t sceneWaitMs_ = 0;
    uint32_t sceneAgeMs_ = 0;
    float sceneX_ = 0;         // leading edge of the sleigh, train or text
    int16_t sceneY_ = 0;
    int8_t sceneDir_ = 1;
    uint8_t giftsDropped_ = 0;
};

#endif // CHRISTMAS_MODE_H
