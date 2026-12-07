#pragma once
#include <cstdint>
#include <string>
#include <vector>

// 패시브 부저 (sysfs 하드웨어 PWM). 소리는 논블로킹: play*() 호출 후 매 프레임 update()
class Buzzer {
public:
    Buzzer();
    ~Buzzer();

    // pwmDir 예: /sys/class/pwm/pwmchip0/pwm0
    bool open(const std::string& pwmDir);
    bool isOpen() const { return fdPeriod_ >= 0; }

    void playLock(uint32_t nowMs);
    void playLineClear(int lines, uint32_t nowMs);
    void playGameOver(uint32_t nowMs);
    void update(uint32_t nowMs);
    void stop();

private:
    struct Note {
        unsigned freq;  // Hz (0 = 무음)
        unsigned ms;
    };
    void start(std::vector<Note> seq, uint32_t nowMs);
    void startNote(uint32_t nowMs);
    void setTone(unsigned freq);
    void silence();
    bool writeInt(int fd, long long v);

    int fdPeriod_ = -1, fdDuty_ = -1, fdEnable_ = -1;
    bool enabled_ = false;
    bool playing_ = false;
    std::vector<Note> seq_;
    size_t idx_ = 0;
    uint32_t noteEnd_ = 0;
};
