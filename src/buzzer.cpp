#include "buzzer.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <cstdio>

Buzzer::Buzzer() = default;

Buzzer::~Buzzer() {
    stop();
    for (int fd : {fdPeriod_, fdDuty_, fdEnable_})
        if (fd >= 0) ::close(fd);
}

bool Buzzer::open(const std::string& dir) {
    fdPeriod_ = ::open((dir + "/period").c_str(), O_WRONLY);
    fdDuty_ = ::open((dir + "/duty_cycle").c_str(), O_WRONLY);
    fdEnable_ = ::open((dir + "/enable").c_str(), O_WRONLY);
    if (fdPeriod_ < 0 || fdDuty_ < 0 || fdEnable_ < 0) {
        std::perror(("buzzer: cannot open " + dir).c_str());
        std::fprintf(stderr,
                     "buzzer: run 'sudo scripts/pwm_setup.sh' first (needs dtoverlay=pwm,pin=18,func=2)\n");
        for (int* fd : {&fdPeriod_, &fdDuty_, &fdEnable_}) {
            if (*fd >= 0) ::close(*fd);
            *fd = -1;
        }
        return false;
    }
    writeInt(fdEnable_, 0);
    return true;
}

bool Buzzer::writeInt(int fd, long long v) {
    char buf[32];
    int n = std::snprintf(buf, sizeof buf, "%lld", v);
    return ::pwrite(fd, buf, static_cast<size_t>(n), 0) == n;
}

void Buzzer::setTone(unsigned freq) {
    long long period = 1000000000LL / freq;  // ns
    // period를 줄일 때 duty가 더 크면 거부되므로 duty를 먼저 0으로
    writeInt(fdDuty_, 0);
    writeInt(fdPeriod_, period);
    writeInt(fdDuty_, period / 2);  // 50% 듀티
    if (!enabled_) {
        writeInt(fdEnable_, 1);
        enabled_ = true;
    }
}

void Buzzer::silence() {
    if (enabled_) {
        writeInt(fdEnable_, 0);
        enabled_ = false;
    }
}

void Buzzer::start(std::vector<Note> seq, uint32_t nowMs) {
    if (!isOpen() || seq.empty()) return;
    seq_ = std::move(seq);
    idx_ = 0;
    playing_ = true;
    startNote(nowMs);
}

void Buzzer::startNote(uint32_t nowMs) {
    const Note& n = seq_[idx_];
    if (n.freq == 0) silence();
    else setTone(n.freq);
    noteEnd_ = nowMs + n.ms;
}

void Buzzer::update(uint32_t nowMs) {
    if (!playing_ || static_cast<int32_t>(nowMs - noteEnd_) < 0) return;
    if (++idx_ >= seq_.size()) {
        stop();
        return;
    }
    startNote(nowMs);
}

void Buzzer::stop() {
    playing_ = false;
    if (isOpen()) silence();
}

void Buzzer::playLock(uint32_t nowMs) { start({{523, 40}}, nowMs); }

void Buzzer::playLineClear(int lines, uint32_t nowMs) {
    // C5 E5 G5 C6 E6: 지운 줄 수가 많을수록 음이 더 길게 올라감
    static const unsigned notes[5] = {523, 659, 784, 1047, 1319};
    int count = lines + 1 > 5 ? 5 : lines + 1;
    std::vector<Note> seq;
    for (int i = 0; i < count; ++i) seq.push_back({notes[i], i == count - 1 ? 140u : 70u});
    start(std::move(seq), nowMs);
}

void Buzzer::playGameOver(uint32_t nowMs) {
    start({{392, 180}, {330, 180}, {262, 180}, {196, 420}}, nowMs);
}
