/* Keyzen 打字课 — 中文转无声调拼音
   数据文件每行格式：4F60 ni
   多音字短语优先匹配，短语表来自 texts.ini 的 [pinyin.phrase]。 */
#include "core.h"

namespace {

void TrimSpaceInPlace(WString& out) {
    while (!out.empty() && out[out.size() - 1] == L' ') out.erase(out.size() - 1);
}

WString TrimSpace(const WString& s) {
    WString out = s;
    TrimSpaceInPlace(out);
    return out;
}

// 常见西文重音，转成可打的 ASCII。
wchar_t FoldLatin(wchar_t ch) {
    switch (ch) {
        case 0x00E0: case 0x00E1: case 0x00E2: case 0x00E3: case 0x00E4: case 0x00E5: return L'a';
        case 0x00E7: return L'c';
        case 0x00E8: case 0x00E9: case 0x00EA: case 0x00EB: return L'e';
        case 0x00EC: case 0x00ED: case 0x00EE: case 0x00EF: return L'i';
        case 0x00F1: return L'n';
        case 0x00F2: case 0x00F3: case 0x00F4: case 0x00F5: case 0x00F6: case 0x00F8: return L'o';
        case 0x00F9: case 0x00FA: case 0x00FB: case 0x00FC: return L'u';
        case 0x00FD: case 0x00FF: return L'y';
        case 0x00C0: case 0x00C1: case 0x00C2: case 0x00C3: case 0x00C4: case 0x00C5: return L'A';
        case 0x00C7: return L'C';
        case 0x00C8: case 0x00C9: case 0x00CA: case 0x00CB: return L'E';
        case 0x00CC: case 0x00CD: case 0x00CE: case 0x00CF: return L'I';
        case 0x00D1: return L'N';
        case 0x00D2: case 0x00D3: case 0x00D4: case 0x00D5: case 0x00D6: case 0x00D8: return L'O';
        case 0x00D9: case 0x00DA: case 0x00DB: case 0x00DC: return L'U';
        case 0x00DD: return L'Y';
        default: return 0;
    }
}

bool IsPinyinPunctuation(wchar_t ch, WString& out) {
    switch (ch) {
        case 0xFF0C: out = L", "; return true;   // ，
        case 0x3002: out = L". "; return true;   // 。
        case 0x3001: out = L", "; return true;   // 、
        case 0xFF1B: out = L"; "; return true;   // ；
        case 0xFF1A: out = L": "; return true;   // ：
        case 0xFF1F: out = L"? "; return true;   // ？
        case 0xFF01: out = L"! "; return true;   // ！
        case 0x201C: case 0x201D: out = L"\" "; return true;
        case 0x2018: case 0x2019: out = L"' "; return true;
        case 0xFF08: out = L"( "; return true;
        case 0xFF09: out = L") "; return true;
        case 0x3010: out = L"[ "; return true;
        case 0x3011: out = L"] "; return true;
        case 0x300A: case 0x300B: out = L"\" "; return true;
        case 0x2014: case 0x2013: out = L"- "; return true;
        case 0x2026: out = L"... "; return true;
        case 0x00B7: out = L" "; return true;
        case 0xFF5E: out = L"~ "; return true;
        default: return false;
    }
}

} // namespace

bool PinyinDict::Load(const WString& dataPath, const Texts& texts, WString& error) {
    chars_.clear();
    phrases_.clear();
    error.clear();

    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(dataPath, bytes, error, 4 * 1024 * 1024)) return false;
    WString text = DecodeBytes(bytes);
    if (text.empty()) {
        error = L"empty pinyin data";
        return false;
    }
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find(L'\n', pos);
        if (end == WString::npos) end = text.size();
        WString line = Trim(text.substr(pos, end - pos));
        pos = end + 1;
        if (line.empty() || line[0] == L'#') {
            if (end == text.size()) break;
            continue;
        }
        size_t sp = line.find(L' ');
        if (sp == WString::npos) {
            if (end == text.size()) break;
            continue;
        }
        WString hex = line.substr(0, sp);
        WString py = Trim(line.substr(sp + 1));
        if (!hex.empty() && !py.empty()) {
            wchar_t* stop = NULL;
            long cp = wcstol(hex.c_str(), &stop, 16);
            if (cp > 0 && cp <= 0xFFFF) {
                chars_[(wchar_t)cp] = py;
            }
        }
        if (end == text.size()) break;
    }
    if (chars_.empty()) {
        error = L"no pinyin entries";
        return false;
    }

    std::vector<std::pair<WString, WString> > raw;
    texts.GetSection(L"pinyin.phrase", raw);
    for (size_t i = 0; i < raw.size(); ++i) {
        WString phrase = Trim(raw[i].first);
        WString py = Trim(raw[i].second);
        if (phrase.size() > 1 && !py.empty()) {
            phrases_.push_back(std::make_pair(phrase, py));
        }
    }
    // 最长短语优先，避免“银行家”被“银行”截断。
    for (size_t i = 0; i + 1 < phrases_.size(); ++i) {
        for (size_t j = 0; j + 1 < phrases_.size() - i; ++j) {
            if (phrases_[j].first.size() < phrases_[j + 1].first.size()) {
                std::swap(phrases_[j], phrases_[j + 1]);
            }
        }
    }
    return true;
}

WString PinyinDict::Lookup(wchar_t ch) const {
    std::map<wchar_t, WString>::const_iterator it = chars_.find(ch);
    if (it == chars_.end()) return WString();
    return it->second;
}

WString PinyinDict::Convert(const WString& raw, int& chineseCount, int& skipped,
                            size_t maxChars) const {
    chineseCount = 0;
    skipped = 0;
    WString out;
    bool afterPinyin = false;
    size_t i = 0;

    while (i < raw.size()) {
        wchar_t ch = raw[i];

        // 多音字短语
        bool phraseHit = false;
        for (size_t p = 0; p < phrases_.size(); ++p) {
            const WString& ph = phrases_[p].first;
            if (i + ph.size() <= raw.size() && raw.compare(i, ph.size(), ph) == 0) {
                if (!out.empty() && out[out.size() - 1] != L' ') out += L' ';
                out += phrases_[p].second;
                out += L' ';
                afterPinyin = true;
                chineseCount += (int)ph.size();
                i += ph.size();
                phraseHit = true;
                break;
            }
        }
        if (phraseHit) continue;

        if (ch == L'\r') {
            ++i;
            continue;
        }
        if (ch == L'\n' || ch == L'\t' || ch == L' ') {
            if (!out.empty() && out[out.size() - 1] != L' ') out += L' ';
            afterPinyin = false;
            ++i;
            continue;
        }
        if (ch >= 32 && ch <= 126) {
            if (afterPinyin && ch != L' ') {
                if (!out.empty() && out[out.size() - 1] != L' ') out += L' ';
            }
            if (ch == L',' || ch == L'.' || ch == L';' || ch == L':' ||
                ch == L'!' || ch == L'?' || ch == L')' || ch == L']') {
                TrimSpaceInPlace(out);
            }
            out += ch;
            afterPinyin = false;
            ++i;
            continue;
        }

        WString punct;
        if (IsPinyinPunctuation(ch, punct)) {
            TrimSpaceInPlace(out);
            out += punct;
            afterPinyin = false;
            ++i;
            continue;
        }

        // 全角字母和数字
        if (ch >= 0xFF01 && ch <= 0xFF5E) {
            wchar_t half = (wchar_t)(ch - 0xFEE0);
            if (afterPinyin) {
                if (!out.empty() && out[out.size() - 1] != L' ') out += L' ';
            }
            out += half;
            afterPinyin = false;
            ++i;
            continue;
        }

        if (IsCjk(ch)) {
            ++chineseCount;
            WString py = Lookup(ch);
            if (py.empty()) {
                ++skipped;
            } else {
                if (!out.empty() && out[out.size() - 1] != L' ') out += L' ';
                out += py;
                out += L' ';
                afterPinyin = true;
            }
            ++i;
            continue;
        }

        wchar_t folded = FoldLatin(ch);
        if (folded) {
            if (afterPinyin) {
                if (!out.empty() && out[out.size() - 1] != L' ') out += L' ';
            }
            out += folded;
            afterPinyin = false;
        } else {
            ++skipped;
        }
        ++i;
    }

    out = TrimSpace(out);
    while (out.find(L"  ") != WString::npos) {
        out = ReplaceAll(out, L"  ", L" ");
    }

    if (out.size() > maxChars) {
        size_t cut = out.rfind(L' ', maxChars);
        if (cut == WString::npos || cut < maxChars / 2) cut = maxChars;
        out = TrimSpace(out.substr(0, cut));
    }
    return out;
}
