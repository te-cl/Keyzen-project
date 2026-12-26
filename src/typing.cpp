/* Keyzen 打字课 — 计时、准确率和错键统计 */
#include "core.h"

namespace {

struct WrongPairGreater {
    bool operator()(const std::pair<wchar_t, int>& a,
                    const std::pair<wchar_t, int>& b) const {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    }
};

} // namespace

TypingSession::TypingSession()
    : index_(0), errors_(0), started_(false), finished_(false), paused_(false),
      startTick_(0), endTick_(0), pausedTotal_(0), pauseTick_(0) {}

void TypingSession::Reset(const WString& target) {
    target_ = target;
    index_ = 0;
    errors_ = 0;
    started_ = false;
    finished_ = false;
    paused_ = false;
    startTick_ = 0;
    endTick_ = 0;
    pausedTotal_ = 0;
    pauseTick_ = 0;
    wrong_.clear();
}

bool TypingSession::Type(wchar_t ch) {
    if (finished_ || paused_) return false;
    if (index_ >= target_.size()) return true;
    if (!started_) {
        started_ = true;
        startTick_ = GetTickCount();
    }
    wchar_t expected = target_[index_];
    if (ch == expected) {
        ++index_;
        if (index_ >= target_.size()) {
            finished_ = true;
            endTick_ = GetTickCount();
        }
        return true;
    }
    ++errors_;
    wrong_[expected] = wrong_[expected] + 1;
    return false;
}

void TypingSession::Pause() {
    if (!started_ || finished_ || paused_) return;
    paused_ = true;
    pauseTick_ = GetTickCount();
}

void TypingSession::Resume() {
    if (!paused_) return;
    pausedTotal_ += GetTickCount() - pauseTick_;
    paused_ = false;
}

void TypingSession::FinishNow() {
    if (finished_) return;
    if (!started_) {
        started_ = true;
        startTick_ = GetTickCount();
    }
    finished_ = true;
    endTick_ = GetTickCount();
}

void TypingSession::Tick() {
    // 计时在 ElapsedMs 里按需计算，这里留空，方便以后加倒计时。
}

int TypingSession::Wpm() const {
    DWORD ms = ElapsedMs();
    if (ms < 1000) return 0;
    double minutes = (double)ms / 60000.0;
    double words = (double)index_ / 5.0;
    int wpm = (int)(words / minutes + 0.5);
    return wpm < 0 ? 0 : wpm;
}

int TypingSession::Accuracy() const {
    int total = (int)index_ + errors_;
    if (total <= 0) return 100;
    return (int)((double)index_ * 100.0 / (double)total + 0.5);
}

DWORD TypingSession::ElapsedMs() const {
    if (!started_) return 0;
    DWORD now = finished_ ? endTick_ : GetTickCount();
    DWORD elapsed = now - startTick_;
    if (elapsed < pausedTotal_) return 0;
    elapsed -= pausedTotal_;
    if (paused_ && !finished_) {
        DWORD p = GetTickCount() - pauseTick_;
        if (elapsed < p) return 0;
        elapsed -= p;
    }
    return elapsed;
}

WString TypingSession::Expected() const {
    if (index_ < target_.size()) return WString(1, target_[index_]);
    return WString();
}

std::vector<std::pair<wchar_t, int> > TypingSession::WrongKeys() const {
    std::vector<std::pair<wchar_t, int> > out;
    for (std::map<wchar_t, int>::const_iterator it = wrong_.begin();
         it != wrong_.end(); ++it) {
        out.push_back(*it);
    }
    std::sort(out.begin(), out.end(), WrongPairGreater());
    return out;
}
