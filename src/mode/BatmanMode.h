#ifndef BATMAN_MODE_H
#define BATMAN_MODE_H

#include "IDisplayMode.h"
#include "../display/IDisplay.h"
#include "../time/TimeService.h"

// Clock above rainy Gotham City. The Bat-Signal searches the sky and calls up a
// glowing outline of the Batman symbol around the time. Then the Batmobile, the
// Joker and Batman himself pass through, and the symbol fades until the next
// call. Everything but thin lines stays black.
class BatmanMode : public IDisplayMode {
public:
    BatmanMode(IDisplay* display, TimeService* timeService);

    void init() override;
    void update() override;
    void cleanup() override;
    uint16_t frameDelayMs() const override { return 20; }

private:
    // Do not use MATRIX_WIDTH for array sizes in headers: the HUB75 library
    // defines a macro with that name for a single panel (64), so the class would
    // get a different size depending on the include order.
#ifdef ESP32
    static constexpr int16_t SCENE_W = 128, SCENE_H = 64;
    static constexpr uint16_t OVAL_MAX = 240;
    static constexpr uint8_t DROPS = 26;
    static constexpr uint8_t STARS = 12;
    static constexpr uint8_t BATS = 10;
#else
    static constexpr int16_t SCENE_W = 64, SCENE_H = 32;
    static constexpr uint16_t OVAL_MAX = 160;
    static constexpr uint8_t DROPS = 10;
    static constexpr uint8_t STARS = 5;
    static constexpr uint8_t BATS = 6;
#endif

    struct Pixel {
        uint8_t x, y;
    };

    struct Drop {
        float x, y, speed;
    };

    struct Bat {
        float x, y, vx, vy;
        bool active;
    };

    enum class Scene : uint8_t { None, Signal, Batmobile, Batman, Joker };

    // Sine wave in -1..1 with the given period; stays exact over long run times.
    float wave(uint32_t periodMs, float phase = 0) const;

    void buildOval();
    void updateSymbol(uint32_t dtMs, uint8_t second);
    bool symbolCalled() const;
    bool insideOval(int16_t x, int16_t y) const;
    uint16_t symbolColor(int16_t x, uint16_t index) const;
    void drawHalo();
    void drawSymbol();
    void drawEdge(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
    void drawClock(int h24, int m, int s);

    void drawStars();
    void drawSkyline();
    void updateRain(uint32_t dtMs);
    void updateLightning(uint32_t dtMs);
    void drawBolt();
    bool flashing() const;

    void releaseBats(uint8_t count);
    void updateBats(uint32_t dtMs);

    void startScene();
    void endScene();
    void updateScene(uint32_t dtMs);
    float signalLock() const;
    void drawSignal();
    void drawBatmobile();
    void drawRope();
    void drawBatman();
    void batmanPosition(int16_t& x, int16_t& y) const;
    void drawLaughter();
    void drawBatarang();
    bool batarangPassed(int16_t x) const;

    void drawPoint(int16_t x, int16_t y, uint16_t color);
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
    void drawSprite(const char* const* rows, uint8_t w, uint8_t h,
                    int16_t x, int16_t y, bool mirror);

    IDisplay* display_;
    TimeService* timeService_;

    bool initialized_ = false;
    uint32_t lastUpdateMs_ = 0;
    uint32_t sceneMs_ = 0;

    Pixel oval_[OVAL_MAX];       // outline, clockwise from the top
    uint16_t ovalCount_ = 0;
    uint8_t ovalHalf_[SCENE_H];  // half width per row, 0 = outside
    Drop drops_[DROPS];
    Pixel stars_[STARS];
    Bat bats_[BATS];
    uint32_t batWaitMs_ = 0;

    int8_t lastSecond_ = -1;
    uint32_t secondMs_ = 0;      // time since the second changed
    uint32_t flareMs_ = 0;       // rest of the flare on a full minute
    float reveal_ = 0;           // 0 = no symbol yet, 1 = fully visible
    uint8_t glow_ = 0;           // brightness of the outline
    uint8_t halo_ = 0;           // brightness of the light around it
    uint16_t head_ = 0;          // outline pixel of the second hand

    uint32_t boltWaitMs_ = 0;
    uint32_t boltAgeMs_ = 0;
    uint16_t boltSeed_ = 0;      // 0 = no lightning

    Scene scene_ = Scene::None;
    Scene nextScene_ = Scene::Signal;
    uint32_t sceneWaitMs_ = 0;
    uint32_t sceneAgeMs_ = 0;
    float sceneX_ = 0;           // front of the car, or the batarang
    int8_t sceneDir_ = 1;
};

#endif // BATMAN_MODE_H
