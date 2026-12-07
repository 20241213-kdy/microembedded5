#include "gpio.hpp"

#include <cstdio>

// libgpiod 버전별 구현: USE_GPIOD2 (v2.x) / USE_GPIOD1 (v1.6.x, Ubuntu 22.04/24.04 기본)
#if defined(USE_GPIOD1) || defined(USE_GPIOD2)
#include <gpiod.h>
#endif

namespace {
constexpr uint32_t DEBOUNCE_MS = 20;
}

struct GpioButtons::Impl {
#if defined(USE_GPIOD2)
    gpiod_line_request* req = nullptr;
    bool ok() const { return req != nullptr; }
    ~Impl() {
        if (req) gpiod_line_request_release(req);
    }
#elif defined(USE_GPIOD1)
    gpiod_chip* chip = nullptr;
    gpiod_line_bulk bulk{};
    bool requested = false;
    bool ok() const { return requested; }
    ~Impl() {
        if (requested) gpiod_line_release_bulk(&bulk);
        if (chip) gpiod_chip_close(chip);
    }
#else
    bool ok() const { return false; }
#endif
    std::array<bool, COUNT> stable{};
    std::array<bool, COUNT> lastRaw{};
    std::array<uint32_t, COUNT> lastChange{};
};

GpioButtons::GpioButtons() : impl_(new Impl) {}
GpioButtons::~GpioButtons() = default;

bool GpioButtons::isOpen() const { return impl_->ok(); }

// ---------------------------------------------------------------- open()
#if defined(USE_GPIOD2)

bool GpioButtons::open(const char* chipPath, const std::array<unsigned int, COUNT>& offsets) {
    gpiod_chip* chip = gpiod_chip_open(chipPath);
    if (!chip) {
        std::perror("gpiod_chip_open");
        return false;
    }
    gpiod_line_settings* settings = gpiod_line_settings_new();
    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_INPUT);
    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);
    gpiod_line_settings_set_active_low(settings, true);  // 눌림 = ACTIVE

    gpiod_line_config* lineCfg = gpiod_line_config_new();
    gpiod_line_config_add_line_settings(lineCfg, offsets.data(), offsets.size(), settings);
    gpiod_request_config* reqCfg = gpiod_request_config_new();
    gpiod_request_config_set_consumer(reqCfg, "tetris-box");

    impl_->req = gpiod_chip_request_lines(chip, reqCfg, lineCfg);
    if (!impl_->req) std::perror("gpiod_chip_request_lines");

    gpiod_request_config_free(reqCfg);
    gpiod_line_config_free(lineCfg);
    gpiod_line_settings_free(settings);
    gpiod_chip_close(chip);
    return impl_->ok();
}

#elif defined(USE_GPIOD1)

bool GpioButtons::open(const char* chipPath, const std::array<unsigned int, COUNT>& offsets) {
    impl_->chip = gpiod_chip_open(chipPath);
    if (!impl_->chip) {
        std::perror("gpiod_chip_open");
        return false;
    }
    unsigned int offs[COUNT];
    for (int i = 0; i < COUNT; ++i) offs[i] = offsets[i];

    if (gpiod_chip_get_lines(impl_->chip, offs, COUNT, &impl_->bulk) != 0) {
        std::perror("gpiod_chip_get_lines");
        return false;
    }
    // 내부 풀업 + active-low (눌림 = 1)
    int flags = GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP | GPIOD_LINE_REQUEST_FLAG_ACTIVE_LOW;
    if (gpiod_line_request_bulk_input_flags(&impl_->bulk, "tetris-box", flags) != 0) {
        std::perror("gpiod_line_request_bulk_input_flags");
        return false;
    }
    impl_->requested = true;
    return true;
}

#else

bool GpioButtons::open(const char*, const std::array<unsigned int, COUNT>&) {
    std::fprintf(stderr, "GPIO support not compiled in (libgpiod missing): keyboard only\n");
    return false;
}

#endif

// ---------------------------------------------------------------- poll()
void GpioButtons::poll(uint32_t nowMs, std::array<bool, COUNT>& down) {
    if (!impl_->ok()) {
        down.fill(false);
        return;
    }
    bool raw[COUNT];
    bool readOk = false;
#if defined(USE_GPIOD2)
    gpiod_line_value v[COUNT];
    if (gpiod_line_request_get_values(impl_->req, v) == 0) {
        for (int i = 0; i < COUNT; ++i) raw[i] = (v[i] == GPIOD_LINE_VALUE_ACTIVE);
        readOk = true;
    }
#elif defined(USE_GPIOD1)
    int v[COUNT];
    if (gpiod_line_get_value_bulk(&impl_->bulk, v) == 0) {
        for (int i = 0; i < COUNT; ++i) raw[i] = (v[i] != 0);
        readOk = true;
    }
#endif
    if (readOk) {
        for (int i = 0; i < COUNT; ++i) {
            if (raw[i] != impl_->lastRaw[i]) {  // 값이 흔들리면 타이머 재시작 (디바운스)
                impl_->lastRaw[i] = raw[i];
                impl_->lastChange[i] = nowMs;
            } else if (raw[i] != impl_->stable[i] && nowMs - impl_->lastChange[i] >= DEBOUNCE_MS) {
                impl_->stable[i] = raw[i];
            }
        }
    }
    down = impl_->stable;
}
