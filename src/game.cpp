/* Keyzen 打字课 — 弹幕游戏逻辑
   玩家位置固定，不处理移动。输入按前缀匹配，优先打离底部最近的词。 */
#include "core.h"

namespace {

unsigned int NextRand(unsigned int& state) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int RandRange(unsigned int& state, int n) {
    if (n <= 1) return 0;
    return (int)(NextRand(state) % (unsigned int)n);
}

} // namespace

BulletGame::BulletGame()
    : target_(-1), mode_(0), difficulty_(1), lives_(4), score_(0), combo_(0),
      maxCombo_(0), killed_(0), errors_(0), correctChars_(0), totalKeys_(0),
      spawnTimer_(0), startTick_(0), started_(false), paused_(false),
      over_(false), flash_(0), justMissed_(false), rng_(1) {}

void BulletGame::Start(const std::vector<WordPair>& words, int mode, int difficulty,
                       unsigned int seed) {
    words_.clear();
    mode_ = mode;
    difficulty_ = difficulty < 0 ? 0 : (difficulty > 2 ? 2 : difficulty);
    rng_ = seed ? seed : 0x1234567u;

    int maxLen = DifficultyMaxLen();
    for (size_t i = 0; i < words.size(); ++i) {
        if ((int)words[i].text.size() <= maxLen || maxLen >= 90) {
            words_.push_back(words[i]);
        }
    }
    if (words_.size() < 6) {
        words_ = words;
    }

    bullets_.clear();
    input_.clear();
    target_ = -1;
    difficulty_ = difficulty < 0 ? 0 : (difficulty > 2 ? 2 : difficulty);
    lives_ = 5 - difficulty_;
    if (lives_ < 3) lives_ = 3;
    score_ = 0;
    combo_ = 0;
    maxCombo_ = 0;
    killed_ = 0;
    errors_ = 0;
    correctChars_ = 0;
    totalKeys_ = 0;
    spawnTimer_ = 0.7f;
    startTick_ = GetTickCount();
    started_ = true;
    paused_ = false;
    over_ = false;
    flash_ = 0;
    justMissed_ = false;

    Spawn();
}

int BulletGame::DifficultyMaxLen() const {
    if (difficulty_ == 0) return 5;
    if (difficulty_ == 1) return 8;
    return 99;
}

float BulletGame::DifficultySpeed() const {
    if (difficulty_ == 0) return 0.085f;
    if (difficulty_ == 1) return 0.145f;
    return 0.225f;
}

float BulletGame::DifficultyInterval() const {
    if (difficulty_ == 0) return 2.5f;
    if (difficulty_ == 1) return 1.75f;
    return 1.15f;
}

int BulletGame::DifficultyMaxBullets() const {
    if (difficulty_ == 0) return 4;
    if (difficulty_ == 1) return 6;
    return 8;
}

void BulletGame::Spawn() {
    if (words_.empty()) return;
    if ((int)bullets_.size() >= DifficultyMaxBullets() + 2) return;

    for (int attempt = 0; attempt < 24; ++attempt) {
        int idx = RandRange(rng_, (int)words_.size());
        const WordPair& w = words_[idx];
        if ((int)w.text.size() > DifficultyMaxLen() && DifficultyMaxLen() < 90) continue;

        bool exists = false;
        for (size_t i = 0; i < bullets_.size(); ++i) {
            if (bullets_[i].alive && bullets_[i].text == w.text) {
                exists = true;
                break;
            }
        }
        if (exists) continue;

        Bullet b;
        b.text = w.text;
        b.meaning = w.meaning;
        b.x = 0.04f + (float)(NextRand(rng_) % 1000) / 1000.0f * 0.72f;
        b.y = 0.0f;
        b.alive = true;
        bullets_.push_back(b);
        return;
    }
}

void BulletGame::Update(float dt) {
    if (over_ || paused_) return;
    if (dt > 0.2f) dt = 0.2f;
    if (dt <= 0) return;
    flash_ -= dt;
    if (flash_ < 0) flash_ = 0;

    if (bullets_.size() < (size_t)DifficultyMaxBullets()) {
        spawnTimer_ -= dt;
        if (spawnTimer_ <= 0) {
            Spawn();
            float jitter = 0.75f + (float)(NextRand(rng_) % 50) / 100.0f;
            spawnTimer_ = DifficultyInterval() * jitter;
        }
    }

    float speed = DifficultySpeed();
    for (size_t i = 0; i < bullets_.size(); ++i) {
        if (!bullets_[i].alive) continue;
        bullets_[i].y += speed * dt;
        if (bullets_[i].y >= 0.94f) {
            bullets_[i].alive = false;
            if (target_ == (int)i) {
                input_.clear();
                target_ = -1;
            }
            if (lives_ > 0) --lives_;
            combo_ = 0;
            if (lives_ <= 0) over_ = true;
        }
    }

    // 清掉出界的，重新算目标。
    std::vector<Bullet> keep;
    keep.reserve(bullets_.size());
    for (size_t i = 0; i < bullets_.size(); ++i) {
        if (bullets_[i].alive) keep.push_back(bullets_[i]);
    }
    bullets_ = keep;
    if (!input_.empty()) {
        int t = FindBest(input_);
        if (t < 0) input_.clear();
        target_ = t;
    } else {
        target_ = -1;
    }
}

int BulletGame::FindBest(const WString& prefix) const {
    if (prefix.empty()) return -1;
    int best = -1;
    int bestComplete = -1;
    float bestY = -1;
    float bestCompleteY = -1;
    for (size_t i = 0; i < bullets_.size(); ++i) {
        if (!bullets_[i].alive) continue;
        if (!StartsWith(bullets_[i].text, prefix)) continue;
        if (bullets_[i].text == prefix) {
            if (bullets_[i].y > bestCompleteY) {
                bestCompleteY = bullets_[i].y;
                bestComplete = (int)i;
            }
        } else if (bullets_[i].y > bestY) {
            bestY = bullets_[i].y;
            best = (int)i;
        }
    }
    return bestComplete >= 0 ? bestComplete : best;
}

void BulletGame::TypeChar(wchar_t ch) {
    if (over_ || paused_) return;
    if (ch < 32 || ch > 126) return;
    ++totalKeys_;
    WString next = input_;
    next += ch;
    int best = FindBest(next);
    if (best < 0) {
        ++errors_;
        combo_ = 0;
        flash_ = 0.28f;
        justMissed_ = true;
        return;
    }
    input_ = next;
    target_ = best;
    ++correctChars_;
    if (bullets_[best].text == input_) {
        int reward = 10 + (int)input_.size() * 2 + combo_ * 3;
        score_ += reward;
        ++combo_;
        if (combo_ > maxCombo_) maxCombo_ = combo_;
        ++killed_;
        bullets_[best].alive = false;
        input_.clear();
        target_ = -1;

        std::vector<Bullet> keep;
        keep.reserve(bullets_.size());
        for (size_t i = 0; i < bullets_.size(); ++i) {
            if (bullets_[i].alive) keep.push_back(bullets_[i]);
        }
        bullets_ = keep;
    }
}

void BulletGame::ClearInput() {
    input_.clear();
    target_ = -1;
}

int BulletGame::Wpm() const {
    if (!started_) return 0;
    DWORD ms = GetTickCount() - startTick_;
    if (ms < 1000) return 0;
    double minutes = (double)ms / 60000.0;
    return (int)(((double)correctChars_ / 5.0) / minutes + 0.5);
}

int BulletGame::Accuracy() const {
    int total = correctChars_ + errors_;
    if (total <= 0) return 100;
    return (int)((double)correctChars_ * 100.0 / (double)total + 0.5);
}
