#include "led.hpp"

#include <cstdio>

#if defined(USE_GPIOD1) || defined(USE_GPIOD2)
#include <gpiod.h>
#endif

struct Led::Impl {
#if defined(USE_GPIOD2)
    gpiod_line_request* req = nullptr;
    unsigned int offset = 0;
    bool ok() const { return req != nullptr; }
    ~Impl() {
        if (req) {
            gpiod_line_request_set_value(req, offset, GPIOD_LINE_VALUE_INACTIVE);
            gpiod_line_request_release(req);
        }
    }
#elif defined(USE_GPIOD1)
    gpiod_chip* chip = nullptr;
    gpiod_line* line = nullptr;
    bool ok() const { return line != nullptr; }
    ~Impl() {
        if (line) {
            gpiod_line_set_value(line, 0);
            gpiod_line_release(line);
        }
        if (chip) gpiod_chip_close(chip);
    }
#else
    bool ok() const { return false; }
#endif
    bool blinking = false;
    bool on = false;
    int remaining = 0;
    uint32_t next = 0, onMs = 0, offMs = 0;
};

Led::Led() : impl_(new Impl) {}
Led::~Led() = default;

bool Led::isOpen() const { return impl_->ok(); }

#if defined(USE_GPIOD2)

bool Led::open(const char* chipPath, unsigned int offset) {
    gpiod_chip* chip = gpiod_chip_open(chipPath);
    if (!chip) {
        std::perror("gpiod_chip_open (led)");
        return false;
    }
    gpiod_line_settings* settings = gpiod_line_settings_new();
    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_INACTIVE);  // 시작은 꺼짐

    gpiod_line_config* lineCfg = gpiod_line_config_new();
    gpiod_line_config_add_line_settings(lineCfg, &offset, 1, settings);
    gpiod_request_config* reqCfg = gpiod_request_config_new();
    gpiod_request_config_set_consumer(reqCfg, "tetris-box-led");

    impl_->req = gpiod_chip_request_lines(chip, reqCfg, lineCfg);
    impl_->offset = offset;
    if (!impl_->req) std::perror("gpiod_chip_request_lines (led)");

    gpiod_request_config_free(reqCfg);
    gpiod_line_config_free(lineCfg);
    gpiod_line_settings_free(settings);
    gpiod_chip_close(chip);
    return impl_->ok();
}

void Led::set(bool on) {
    if (impl_->req)
        gpiod_line_request_set_value(impl_->req, impl_->offset,
                                     on ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE);
}

#elif defined(USE_GPIOD1)

bool Led::open(const char* chipPath, unsigned int offset) {
    impl_->chip = gpiod_chip_open(chipPath);
    if (!impl_->chip) {
        std::perror("gpiod_chip_open (led)");
        return false;
    }
    impl_->line = gpiod_chip_get_line(impl_->chip, offset);
    if (!impl_->line || gpiod_line_request_output(impl_->line, "tetris-box-led", 0) != 0) {
        std::perror("gpiod_line_request_output (led)");
        impl_->line = nullptr;
        return false;
    }
    return true;
}

void Led::set(bool on) {
    if (impl_->line) gpiod_line_set_value(impl_->line, on ? 1 : 0);
}

#else

bool Led::open(const char*, unsigned int) {
    std::fprintf(stderr, "LED support not compiled in (libgpiod missing)\n");
    return false;
}
void Led::set(bool) {}

#endif

void Led::blink(int count, uint32_t onMs, uint32_t offMs, uint32_t nowMs) {
    if (count <= 0) return;
    impl_->blinking = true;
    impl_->remaining = count;
    impl_->onMs = onMs;
    impl_->offMs = offMs;
    impl_->on = true;
    impl_->next = nowMs + onMs;
    set(true);
}

void Led::update(uint32_t nowMs) {
    Impl& s = *impl_;
    if (!s.blinking || static_cast<int32_t>(nowMs - s.next) < 0) return;
    if (s.on) {
        set(false);
        s.on = false;
        if (--s.remaining <= 0) {
            s.blinking = false;
            return;
        }
        s.next = nowMs + s.offMs;
    } else {
        set(true);
        s.on = true;
        s.next = nowMs + s.onMs;
    }
}
