#include "ClockMode.h"
#include <Adafruit_NeoPixel.h>

ClockMode::ClockMode(IDisplay* display, TimeService* timeService, int variant)
    : display_(display), timeService_(timeService),
      timeOverlay_(display, timeService), variant_(variant),
      x1_(0), y1_(0), stepX_(1), stepY_(1),
      v2Initialized_(false), v3Initialized_(false), v4Initialized_(false),
      lines_(nullptr), xVals_(nullptr), yVals_(nullptr) {}

void ClockMode::init() {
    x1_ = 0;
    y1_ = 0;
    stepX_ = 1;
    stepY_ = 1;
    v2Initialized_ = false;
    v3Initialized_ = false;
    v4Initialized_ = false;
    if (variant_ >= 3) {
        initCircleVals();
    }
}

void ClockMode::update() {
    switch (variant_) {
        case 1: updateVariant1(); break;
        case 2: updateVariant2(); break;
        case 3: updateVariant3(); break;
        case 4: updateVariant4(); break;
    }
}

void ClockMode::cleanup() {
    freeCircleVals();
    freeLines();
    v2Initialized_ = false;
    v3Initialized_ = false;
    v4Initialized_ = false;
}

uint16_t ClockMode::frameDelayMs() const {
    return variant_ == 1 ? 30 : 20;
}

void ClockMode::initCircleVals() {
    if (xVals_ == nullptr) {
        xVals_ = new int[360];
        yVals_ = new int[360];
    }
}

void ClockMode::freeCircleVals() {
    if (xVals_ != nullptr) {
        delete[] xVals_;
        xVals_ = nullptr;
    }
    if (yVals_ != nullptr) {
        delete[] yVals_;
        yVals_ = nullptr;
    }
}

void ClockMode::initLines(int count) {
    if (lines_ == nullptr) {
        lines_ = new line_t[count]();
    }
}

void ClockMode::freeLines() {
    delete[] lines_;
    lines_ = nullptr;
}

void ClockMode::updateVariant1() {
    int w = display_->width() - 1;
    int h = display_->height() - 1;

    if (x1_ == w) stepX_ = -1;
    if (x1_ == 0) stepX_ = 1;
    if (y1_ == h) stepY_ = -1;
    if (y1_ == 0) stepY_ = 1;

    display_->showBuffer();
    display_->clearScreen();

    display_->drawLine(x1_, 0, w - x1_, h, myRED);
    display_->drawLine(w - x1_, 0, x1_, h, myBLUE);
    display_->drawLine(0, y1_, w, h - y1_, myGREEN);
    display_->drawLine(0, h - y1_, w, y1_, myYELLOW);

    timeOverlay_.drawTimeWithBackground();

    x1_ += stepX_;
    y1_ += stepY_;
}

void ClockMode::updateVariant2() {
    const byte width = MATRIX_WIDTH / 2;
    const byte height = MATRIX_HEIGHT / 2;
    byte radius = width + 5;

    if (!v2Initialized_) {
        initLines(V2_SIZE);
        for (int i = 0; i < V2_SIZE; i++) {
            lines_[i].x1 = sin(i * PI / V2_SIZE) * radius + width;
            lines_[i].y1 = cos(i * PI / V2_SIZE) * radius + height;
            lines_[i].x2 = sin(i * PI / V2_SIZE + PI) * radius + width;
            lines_[i].y2 = cos(i * PI / V2_SIZE + PI) * radius + height;
            lines_[i].color = myCOLORS[i % 7 + 1];
            lines_[i].arc = i * PI / V2_SIZE;
        }
        v2Initialized_ = true;
    }

    display_->showBuffer();
    display_->clearScreen();

    for (int i = 0; i < V2_SIZE; i++) {
        display_->drawLine(lines_[i].x1, lines_[i].y1, lines_[i].x2, lines_[i].y2, lines_[i].color);
        lines_[i].arc -= PI * 0.2 / 180;
        if (lines_[i].arc < 2 * PI) lines_[i].arc += 2 * PI;

        double arc = lines_[i].arc;
        lines_[i].x1 = sin(arc) * radius + width;
        lines_[i].y1 = cos(arc) * radius + height;
        lines_[i].x2 = sin(arc + PI) * radius + width;
        lines_[i].y2 = cos(arc + PI) * radius + height;
    }
    timeOverlay_.drawTimeWithBackground();
}

void ClockMode::updateVariant3() {
    byte radius = MATRIX_WIDTH / 2 + 5;
    const int step = 360 / V3_SIZE;

    if (!v3Initialized_) {
        initLines(V3_SIZE);
        initCircleVals();
        for (int i = 0; i < 360; i++) {
            xVals_[i] = sin(i / 180.0 * PI) * radius + MATRIX_WIDTH / 2;
            yVals_[i] = cos(i / 180.0 * PI) * radius + MATRIX_HEIGHT / 2;
        }
        for (int i = 0; i < V3_SIZE; i++) {
            lines_[i].x1 = xVals_[i * step];
            lines_[i].y1 = yVals_[i * step];
            int step2 = (i + 1) * step;
            if (step2 >= 360) step2 -= 360;
            lines_[i].x2 = xVals_[(i + 1) * step];
            lines_[i].y2 = yVals_[(i + 1) * step];
            lines_[i].color = myCOLORS[i % 7];
            lines_[i].degree = i * step;
        }
        v3Initialized_ = true;
    }

    display_->showBuffer();
    display_->clearScreen();

    for (int i = 0; i < V3_SIZE; i++) {
        lines_[i].degree -= 0.2;
        if (lines_[i].degree < 0) lines_[i].degree += 360;

        display_->fillTriangle(MATRIX_WIDTH / 2, MATRIX_HEIGHT / 2,
                               lines_[i].x1, lines_[i].y1,
                               lines_[i].x2, lines_[i].y2,
                               lines_[i].color);

        int degree = lines_[i].degree;
        lines_[i].x1 = xVals_[degree];
        lines_[i].y1 = yVals_[degree];
        int step2 = degree + step;
        if (step2 >= 360) step2 -= 360;
        lines_[i].x2 = xVals_[step2];
        lines_[i].y2 = yVals_[step2];
    }
    timeOverlay_.drawTimeWithBackground();
}

void ClockMode::updateVariant4() {
    timeService_->update();
    int w = display_->width();
    int h = display_->height();
    byte radius = h + 10;
    const int step = 360 / V4_SIZE;

    if (!v4Initialized_) {
        initLines(V4_SIZE);
        initCircleVals();
        for (int i = 0; i < 360; i++) {
            xVals_[i] = sin(i / 180.0 * PI) * radius + w / 2;
            yVals_[i] = cos(i / 180.0 * PI) * radius + h / 2;
        }
        for (int i = 0; i < V4_SIZE; i++) {
            lines_[i].x1 = xVals_[i * step];
            lines_[i].y1 = yVals_[i * step];
            int step2 = (i + 1) * step;
            if (step2 >= 360) step2 -= 360;
            lines_[i].x2 = xVals_[(i + 1) * step];
            lines_[i].y2 = yVals_[(i + 1) * step];
            uint32_t c32 = Adafruit_NeoPixel::gamma32(Adafruit_NeoPixel::ColorHSV(65536L / V4_SIZE * i));
            lines_[i].color = display_->color565((c32 & 0xff0000) >> 16, (c32 & 0xff00) >> 8, c32 & 0xff);
            lines_[i].degree = i * step;
        }
        v4Initialized_ = true;
    }

    display_->showBuffer();
    display_->clearScreen();

    for (int i = 0; i < V4_SIZE; i++) {
        lines_[i].degree -= 2;
        if (lines_[i].degree < 0) lines_[i].degree += 360;

        display_->fillTriangle(w / 2, h / 2,
                               lines_[i].x1, lines_[i].y1,
                               lines_[i].x2, lines_[i].y2,
                               lines_[i].color);

        int degree = lines_[i].degree;
        lines_[i].x1 = xVals_[degree];
        lines_[i].y1 = yVals_[degree];
        int step2 = degree + step;
        if (step2 >= 360) step2 -= 360;
        lines_[i].x2 = xVals_[step2];
        lines_[i].y2 = yVals_[step2];
    }
    timeOverlay_.drawTimeWithBackground();
}
