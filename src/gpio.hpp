#pragma once
#include <array>
#include <cstdint>
#include <memory>

// GPIO 택트 버튼 5개 (내부 풀업, 누르면 GND 연결 = active-low) + 소프트웨어 디바운스
class GpioButtons {
public:
    static constexpr int COUNT = 5;

    GpioButtons();
    ~GpioButtons();

    bool open(const char* chipPath, const std::array<unsigned int, COUNT>& offsets);
    bool isOpen() const;
    // down[i] = i번째 버튼이 (디바운스 후) 눌려 있는지
    void poll(uint32_t nowMs, std::array<bool, COUNT>& down);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
