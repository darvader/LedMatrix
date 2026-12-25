#ifndef SPACE_BATTLE_MODE_H
#define SPACE_BATTLE_MODE_H

#include "IDisplayMode.h"
#include "../display/IDisplay.h"
#include "../time/TimeService.h"

// Clock above a Star Wars story told in a loop: a fleet battle in space, the
// Death Star firing its superlaser, a lightsaber duel in the throne room, the
// trench run, and the Death Star blowing up.
class SpaceBattleMode : public IDisplayMode {
public:
    SpaceBattleMode(IDisplay* display, TimeService* timeService);

    void init() override;
    void update() override;
    void cleanup() override;
    uint16_t frameDelayMs() const override { return 20; }

private:
#ifdef ESP32
    static constexpr uint8_t STARS = 34;
    static constexpr uint8_t SHIPS = 8;
    static constexpr uint8_t BOLTS = 16;
    static constexpr uint8_t BLASTS = 7;
#else
    static constexpr uint8_t STARS = 14;
    static constexpr uint8_t SHIPS = 5;
    static constexpr uint8_t BOLTS = 9;
    static constexpr uint8_t BLASTS = 5;
#endif

    enum class Act : uint8_t { Intro, Battle, Superlaser, Duel, Trench, Explosion };
    enum class ShipType : uint8_t { None, XWing, Tie, Falcon };

    struct Star {
        float x;
        uint8_t y, layer;
    };

    struct Ship {
        float x, y, speed, phase;
        int16_t reloadMs;
        ShipType type;
        int8_t dir;
        uint8_t hits;       // hits left before it blows up
    };

    struct Bolt {
        float x, y, vx, vy;
        int16_t lifeMs;     // 0 = free
        bool empire;
        bool heavy;         // between the big ships, ignores fighters
    };

    struct Blast {
        float x, y;
        uint16_t ageMs;
        uint8_t size;       // 0 = free
    };

    struct Sprite {
        const char* const* rows;
        uint8_t w, h;
    };

    float wave(uint32_t periodMs, float phase = 0) const;

    void startAct(Act act);
    void drawStars(uint32_t dtMs, float speed);
    void drawClock(int h24, int m, int s);

    void drawIntro();
    void updateBattle(uint32_t dtMs);
    void updateSuperlaser(uint32_t dtMs);
    void updateDuel(uint32_t dtMs);
    void drawTrench(uint32_t dtMs);
    void drawExplosion();

    static Sprite spriteOf(ShipType type);
    void spawnWave();
    void spawnShip(ShipType type, int8_t dir, float y, float behind);
    const Ship* findTarget(const Ship& ship, bool behind) const;
    void updateShips(uint32_t dtMs);
    void fire(float x, float y, float targetX, float targetY, bool empire, bool heavy);
    void updateBolts(uint32_t dtMs);
    void addBlast(float x, float y, uint8_t size);
    void updateBlasts(uint32_t dtMs);

    void drawDestroyer(int16_t x, int16_t y);
    void drawCruiser(int16_t x, int16_t y);
    void drawDeathStar(int16_t cx, int16_t cy, int16_t r);

    void nextStrike();
    void drawThroneRoom();
    void drawFighter(bool vader, int16_t x, bool walking);
    void drawSaber(int16_t x, int16_t y, float angle, uint16_t core, uint16_t glow);

    void drawWallPanel(int16_t vx, int16_t vy, int8_t side, float zNear, float zFar,
                       float top, float bottom, uint16_t color);

    void drawPoint(int16_t x, int16_t y, uint16_t color);
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
    void drawBox(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawDisc(int16_t cx, int16_t cy, int16_t r, uint16_t color);
    void drawSprite(const Sprite& sprite, int16_t x, int16_t y, bool mirror);
    void drawText(const char* text, int16_t x, int16_t y, uint16_t color);

    IDisplay* display_;
    TimeService* timeService_;

    bool initialized_ = false;
    uint32_t lastUpdateMs_ = 0;
    uint32_t sceneMs_ = 0;

    Act act_ = Act::Intro;
    uint32_t actMs_ = 0;

    Star stars_[STARS];
    Ship ships_[SHIPS];
    Bolt bolts_[BOLTS];
    Blast blasts_[BLASTS];
    int32_t waveWaitMs_ = 0;
    int32_t heavyWaitMs_ = 0;
    uint8_t waveCount_ = 0;
    bool eventDone_ = false;     // the one-off explosion of the current act

    // Duel. Angles are measured from straight up towards the opponent.
    float duelX_ = 0, duelTarget_ = 0;
    float lukeFrom_ = 0, lukeTo_ = 0, vaderFrom_ = 0, vaderTo_ = 0;
    uint16_t strikeMs_ = 0, strikeLength_ = 1, strikeHold_ = 0;
    int8_t contactX_ = 0, contactY_ = 0;
    bool contact_ = false;
};

#endif // SPACE_BATTLE_MODE_H
