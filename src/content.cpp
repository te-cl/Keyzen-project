/* Keyzen 打字课 — 课程文本生成、分页、词表与 txt 导入 */
#include "core.h"

namespace {

struct Rng {
    unsigned int state;
    explicit Rng(unsigned int seed) : state(seed ? seed : 0x9E3779B9u) {}
    unsigned int Next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
    int Range(int n) {
        if (n <= 1) return 0;
        return (int)(Next() % (unsigned int)n);
    }
};

WString PickChar(const WString& s, Rng& rng) {
    if (s.empty()) return WString();
    wchar_t ch = s[rng.Range((int)s.size())];
    WString out;
    out.push_back(ch);
    return out;
}

// 新键重复、与旧键交替、三键组合。所有单元都是可打的 ASCII。
WString DrillUnit(const Lesson& lesson, Rng& rng) {
    WString fresh = lesson.newKeys;
    if (fresh.empty()) fresh = lesson.keys;
    if (fresh.empty()) return WString(L"as");
    WString k = PickChar(fresh, rng);
    int roll = rng.Range(100);
    if (roll < 35) {
        WString out;
        int n = 2 + rng.Range(3);
        for (int i = 0; i < n; ++i) out += k;
        return out;
    }
    WString other = PickChar(lesson.keys, rng);
    if (other == k) {
        other = k; // 只有一个键时重复也合法，不能引入课程外的字母
    }
    if (roll < 65) return k + other;
    if (roll < 85) return other + k;
    return k + other + k;
}

WString PickWord(const std::vector<WString>& words, Rng& rng) {
    if (words.empty()) return WString();
    return words[rng.Range((int)words.size())];
}

} // namespace

bool LoadLessons(const Texts& texts, std::vector<Lesson>& out, WString& error) {
    out.clear();
    error.clear();
    for (int i = 1; i <= 64; ++i) {
        WString section = WString(L"lesson.") + IntToString(i);
        if (!texts.Has(section, L"title")) break;
        Lesson l;
        l.index = i;
        l.title = texts.Get(section, L"title");
        l.tip = texts.Get(section, L"tip");
        l.keys = texts.Get(section, L"keys");
        l.newKeys = texts.Get(section, L"newkeys");
        l.target = texts.GetInt(section, L"target", 60);
        WString bias = texts.Get(section, L"wordbias");
        if (!bias.empty()) l.wordBias = wcstod(bias.c_str(), NULL);
        std::vector<WString> words = Split(texts.Get(section, L"words"), L'|');
        for (size_t k = 0; k < words.size(); ++k) {
            WString w = Trim(words[k]);
            if (!w.empty()) l.words.push_back(w);
        }
        if (l.keys.empty()) {
            error = L"lesson " + IntToString(i) + L" has no keys";
            return false;
        }
        out.push_back(l);
    }
    if (out.empty()) {
        error = L"no lessons";
        return false;
    }
    return true;
}

WString GenerateCourseText(const Lesson& lesson, unsigned int seed) {
    Rng rng(seed);
    WString fresh = lesson.newKeys;
    std::vector<WString> parts;
    int length = 0;

    // 第一段一定练新键，让手感先落在这一课上。
    if (!fresh.empty()) {
        WString k = PickChar(fresh, rng);
        WString first = k + k + L" " + k;
        parts.push_back(first);
        length += (int)first.size();
    } else if (!lesson.words.empty()) {
        WString w = PickWord(lesson.words, rng);
        parts.push_back(w);
        length += (int)w.size();
    }

    int guard = 0;
    while (length < lesson.target && guard < 400) {
        ++guard;
        WString unit;
        bool useWord = !lesson.words.empty() &&
                       (rng.Range(1000) < (int)(lesson.wordBias * 1000.0));
        if (useWord) unit = PickWord(lesson.words, rng);
        else unit = DrillUnit(lesson, rng);
        if (unit.empty()) continue;
        if (!parts.empty() && unit == parts.back()) continue;
        parts.push_back(unit);
        length += (int)unit.size() + 1;
    }

    WString out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) out += L" ";
        out += parts[i];
    }
    return out;
}

std::vector<WString> SplitPages(const WString& text, size_t maxChars) {
    std::vector<WString> pages;
    if (text.empty()) return pages;
    if (maxChars < 40) maxChars = 40;

    // 按空格切块，句内标点跟着前一个词走。
    std::vector<WString> words;
    WString cur;
    for (size_t i = 0; i < text.size(); ++i) {
        wchar_t ch = text[i];
        if (ch == L' ' || ch == L'\t' || ch == L'\r' || ch == L'\n') {
            if (!cur.empty()) {
                words.push_back(cur);
                cur.clear();
            }
        } else {
            cur.push_back(ch);
        }
    }
    if (!cur.empty()) words.push_back(cur);

    // 再按句子分组。分页优先落在句号、问号、叹号后面。
    std::vector<std::vector<WString> > sentences;
    std::vector<WString> sentence;
    for (size_t i = 0; i < words.size(); ++i) {
        sentence.push_back(words[i]);
        wchar_t last = words[i].empty() ? 0 : words[i][words[i].size() - 1];
        if (last == L'.' || last == L'!' || last == L'?' || last == L';') {
            sentences.push_back(sentence);
            sentence.clear();
        }
    }
    if (!sentence.empty()) sentences.push_back(sentence);

    WString page;
    for (size_t s = 0; s < sentences.size(); ++s) {
        WString whole;
        for (size_t w = 0; w < sentences[s].size(); ++w) {
            if (w) whole += L" ";
            whole += sentences[s][w];
        }
        if (!page.empty() && page.size() + 1 + whole.size() > maxChars) {
            pages.push_back(page);
            page.clear();
        }
        if (page.empty() && whole.size() <= maxChars) {
            page = whole;
            continue;
        }
        // 句子本身太长，或者当前页已经装不下，就按词拆。
        for (size_t w = 0; w < sentences[s].size(); ++w) {
            size_t extra = sentences[s][w].size() + (page.empty() ? 0 : 1);
            if (!page.empty() && page.size() + extra > maxChars) {
                pages.push_back(page);
                page.clear();
            }
            if (!page.empty()) page += L" ";
            page += sentences[s][w];
        }
    }
    if (!page.empty()) pages.push_back(page);
    return pages;
}

static int KeySuffixNumber(const WString& key) {
    size_t i = key.size();
    while (i > 0 && key[i - 1] >= L'0' && key[i - 1] <= L'9') --i;
    if (i == key.size()) return 0;
    return (int)wcstol(key.substr(i).c_str(), NULL, 10);
}

struct NumberedWordLess {
    bool operator()(const std::pair<int, WordPair>& a,
                    const std::pair<int, WordPair>& b) const {
        return a.first < b.first;
    }
};

bool LoadWordPairs(const Texts& texts, const WString& section,
                   std::vector<WordPair>& out) {
    out.clear();
    std::vector<std::pair<WString, WString> > raw;
    texts.GetSection(section, raw);
    std::vector<std::pair<int, WordPair> > numbered;
    for (size_t i = 0; i < raw.size(); ++i) {
        size_t bar = raw[i].second.find(L'|');
        if (bar == WString::npos) continue;
        WordPair p;
        p.text = Trim(raw[i].second.substr(0, bar));
        p.meaning = Trim(raw[i].second.substr(bar + 1));
        if (p.text.empty()) continue;
        std::pair<int, WordPair> item(KeySuffixNumber(raw[i].first), p);
        numbered.push_back(item);
    }
    std::sort(numbered.begin(), numbered.end(), NumberedWordLess());
    for (size_t i = 0; i < numbered.size(); ++i) out.push_back(numbered[i].second);
    return !out.empty();
}

bool LoadTxtFile(const WString& path, WString& out, WString& error) {
    out.clear();
    error.clear();
    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(path, bytes, error, KEYZEN_MAX_FILE)) return false;
    out = DecodeBytes(bytes);
    if (out.empty()) {
        error = L"empty";
        return false;
    }
    // 统一换行，后续按空格重新分页。
    out = ReplaceAll(out, L"\r\n", L"\n");
    out = ReplaceAll(out, L"\r", L"\n");
    return true;
}
