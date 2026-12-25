#ifndef COLORS_H
#define COLORS_H

#include <Arduino.h>

inline uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// Hue, saturation and value in 0..255 (hue wraps around the colour wheel).
inline uint16_t hsvTo565(uint8_t h, uint8_t s, uint8_t v) {
    if (s == 0) return color565(v, v, v);
    const uint8_t region = h / 43;
    const uint8_t rem = (h - region * 43) * 6;
    const uint8_t p = (v * (255 - s)) >> 8;
    const uint8_t q = (v * (255 - ((s * rem) >> 8))) >> 8;
    const uint8_t t = (v * (255 - ((s * (255 - rem)) >> 8))) >> 8;
    switch (region) {
        case 0:  return color565(v, t, p);
        case 1:  return color565(q, v, p);
        case 2:  return color565(p, v, t);
        case 3:  return color565(p, q, v);
        case 4:  return color565(t, p, v);
        default: return color565(v, p, q);
    }
}

// Scale an RGB565 colour by level/255 (used for fades).
inline uint16_t dim565(uint16_t c, uint8_t level) {
    const uint8_t r = ((c >> 11) & 0x1F) * level / 255;
    const uint8_t g = ((c >> 5) & 0x3F) * level / 255;
    const uint8_t b = (c & 0x1F) * level / 255;
    return (r << 11) | (g << 5) | b;
}

// Standard colors
constexpr uint16_t myRED     = ((255 & 0xF8) << 8) | ((0 & 0xFC) << 3) | (0 >> 3);
constexpr uint16_t myGREEN   = ((0 & 0xF8) << 8) | ((255 & 0xFC) << 3) | (0 >> 3);
constexpr uint16_t myBLUE    = ((0 & 0xF8) << 8) | ((0 & 0xFC) << 3) | (255 >> 3);
constexpr uint16_t myWHITE   = ((255 & 0xF8) << 8) | ((255 & 0xFC) << 3) | (255 >> 3);
constexpr uint16_t myYELLOW  = ((255 & 0xF8) << 8) | ((255 & 0xFC) << 3) | (0 >> 3);
constexpr uint16_t myOrange  = ((255 & 0xF8) << 8) | ((127 & 0xFC) << 3) | (0 >> 3);
constexpr uint16_t myCYAN    = ((0 & 0xF8) << 8) | ((255 & 0xFC) << 3) | (255 >> 3);
constexpr uint16_t myMAGENTA = ((255 & 0xF8) << 8) | ((0 & 0xFC) << 3) | (255 >> 3);
constexpr uint16_t myBLACK   = 0;
constexpr uint16_t timeoutColor = ((0 & 0xF8) << 8) | ((50 & 0xFC) << 3) | (50 >> 3);

// Team colours shared by the scoreboard and the volleyball clock.
constexpr uint16_t TEAM_LEFT_COLOR  = ((0 & 0xF8) << 8) | ((170 & 0xFC) << 3) | (255 >> 3);
constexpr uint16_t TEAM_RIGHT_COLOR = ((255 & 0xF8) << 8) | ((140 & 0xFC) << 3) | (0 >> 3);

constexpr uint16_t myCOLORS[9] = {myBLACK, myRED, myGREEN, myBLUE, myOrange, myYELLOW, myCYAN, myMAGENTA, myWHITE};

#endif // COLORS_H
