#ifndef LAZY_MODE_H
#define LAZY_MODE_H

#include "IDisplayMode.h"
#include "../display/IDisplay.h"
#include "../time/TimeService.h"
#include <new>

// Creates a mode when it is selected and deletes it when another one takes over.
// Heap is scarce next to the display buffers and WiFi, so that a clock should
// not occupy any while it is not shown.
template <class Mode>
class LazyMode : public IDisplayMode {
public:
    LazyMode(IDisplay* display, TimeService* timeService)
        : display_(display), timeService_(timeService) {}
    ~LazyMode() override { delete mode_; }
    LazyMode(const LazyMode&) = delete;
    LazyMode& operator=(const LazyMode&) = delete;

    void init() override {
        if (mode_ == nullptr) mode_ = new (std::nothrow) Mode(display_, timeService_);
        if (mode_ != nullptr) mode_->init();
    }

    void update() override {
        if (mode_ == nullptr) init();  // try again if there was no memory
        if (mode_ != nullptr) mode_->update();
    }

    void cleanup() override {
        if (mode_ == nullptr) return;
        mode_->cleanup();
        delete mode_;
        mode_ = nullptr;
    }

    uint16_t frameDelayMs() const override {
        return mode_ != nullptr ? mode_->frameDelayMs() : 20;
    }

private:
    IDisplay* display_;
    TimeService* timeService_;
    Mode* mode_ = nullptr;
};

#endif // LAZY_MODE_H
