#pragma once
#include <cstdint>
#include <memory>

// GPIO 출력 LED. 깜빡임은 논블로킹(게임 루프를 멈추지 않음): blink() 호출 후 매 프레임 update()
class Led {
public:
    Led();
    ~Led();

    bool open(const char* chipPath, unsigned int offset);
    bool isOpen() const;

    void set(bool on);
    // count번 깜빡임 (onMs 켜짐 / offMs 꺼짐). 진행 중이면 새 패턴으로 교체
    void blink(int count, uint32_t onMs, uint32_t offMs, uint32_t nowMs);
    void update(uint32_t nowMs);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
