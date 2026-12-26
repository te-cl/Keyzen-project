/* Keyzen 打字课 — 编码、文件与文本总表 */
#include "core.h"

#include <cctype>

std::string WideToUtf8(const WString& s) {
    if (s.empty()) return std::string();
    int need = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(),
                                   NULL, 0, NULL, NULL);
    if (need <= 0) return std::string();
    std::string out;
    out.resize(need);
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(),
                        &out[0], need, NULL, NULL);
    return out;
}

WString Utf8ToWide(const std::string& s) {
    if (s.empty()) return WString();
    int need = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
    if (need <= 0) return WString();
    WString out;
    out.resize(need);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(),
                        &out[0], need);
    return out;
}

WString AnsiToWide(const std::string& s) {
    if (s.empty()) return WString();
    int need = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), NULL, 0);
    if (need <= 0) return WString();
    WString out;
    out.resize(need);
    MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &out[0], need);
    return out;
}

std::string WideToAnsi(const WString& s) {
    if (s.empty()) return std::string();
    int need = WideCharToMultiByte(CP_ACP, 0, s.c_str(), (int)s.size(),
                                   NULL, 0, NULL, NULL);
    if (need <= 0) return std::string();
    std::string out;
    out.resize(need);
    WideCharToMultiByte(CP_ACP, 0, s.c_str(), (int)s.size(),
                        &out[0], need, NULL, NULL);
    return out;
}

WString DecodeBytes(const std::vector<unsigned char>& b) {
    if (b.empty()) return WString();
    size_t off = 0;

    // UTF-16 LE
    if (b.size() >= 2 && b[0] == 0xFF && b[1] == 0xFE) {
        off = 2;
        WString out;
        out.reserve((b.size() - off) / 2);
        for (size_t i = off; i + 1 < b.size(); i += 2) {
            out.push_back((wchar_t)(b[i] | (b[i + 1] << 8)));
        }
        return out;
    }
    // UTF-16 BE
    if (b.size() >= 2 && b[0] == 0xFE && b[1] == 0xFF) {
        off = 2;
        WString out;
        out.reserve((b.size() - off) / 2);
        for (size_t i = off; i + 1 < b.size(); i += 2) {
            out.push_back((wchar_t)((b[i] << 8) | b[i + 1]));
        }
        return out;
    }
    // UTF-8 BOM
    if (b.size() >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) {
        off = 3;
    }

    std::string s((const char*)&b[off], b.size() - off);
    if (!s.empty()) {
        int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                       s.c_str(), (int)s.size(), NULL, 0);
        if (need > 0) {
            WString out;
            out.resize(need);
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(),
                                &out[0], need);
            return out;
        }
    }
    // 退回系统 ANSI。中文 XP 上就是 GBK。
    return AnsiToWide(s);
}

bool ReadFileBytes(const WString& path, std::vector<unsigned char>& out,
                   WString& error, size_t limitBytes) {
    out.clear();
    error.clear();
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        error = L"open";
        return false;
    }
    LARGE_INTEGER size;
    if (!GetFileSizeEx(h, &size)) {
        CloseHandle(h);
        error = L"size";
        return false;
    }
    if (size.QuadPart < 0 || (unsigned long long)size.QuadPart > limitBytes) {
        CloseHandle(h);
        error = L"limit";
        return false;
    }
    out.resize((size_t)size.QuadPart);
    size_t done = 0;
    while (done < out.size()) {
        DWORD read = 0;
        DWORD want = (DWORD)((out.size() - done) > 65536 ? 65536 : (out.size() - done));
        if (!ReadFile(h, &out[done], want, &read, NULL) || read == 0) {
            CloseHandle(h);
            out.clear();
            error = L"read";
            return false;
        }
        done += read;
    }
    CloseHandle(h);
    return true;
}

bool FileExists(const WString& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

WString GetExeDir() {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(NULL, buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
    WString path(buf, n);
    size_t pos = path.find_last_of(L"\\/");
    if (pos == WString::npos) return WString(L".");
    return path.substr(0, pos);
}

WString PathJoin(const WString& a, const WString& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    wchar_t last = a[a.size() - 1];
    if (last == L'\\' || last == L'/') return a + b;
    return a + L"\\" + b;
}

WString PathDirName(const WString& path) {
    size_t pos = path.find_last_of(L"\\/");
    if (pos == WString::npos) return WString();
    return path.substr(0, pos);
}

WString ToLower(const WString& s) {
    WString out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        wchar_t ch = out[i];
        if (ch >= L'A' && ch <= L'Z') out[i] = (wchar_t)(ch - L'A' + L'a');
    }
    return out;
}

WString Trim(const WString& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    return s.substr(a, b - a);
}

bool StartsWith(const WString& s, const WString& prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

std::vector<WString> Split(const WString& s, wchar_t sep) {
    std::vector<WString> out;
    WString cur;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == sep) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(s[i]);
        }
    }
    out.push_back(cur);
    return out;
}

WString ReplaceAll(WString s, const WString& from, const WString& to) {
    if (from.empty()) return s;
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != WString::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

WString IntToString(int value) {
    wchar_t buf[32];
    wsprintfW(buf, L"%d", value);
    return WString(buf);
}

WString FormatDateYmd(const SYSTEMTIME& st) {
    wchar_t buf[32];
    wsprintfW(buf, L"%04d-%02d-%02d", (int)st.wYear, (int)st.wMonth, (int)st.wDay);
    return WString(buf);
}

bool IsCjk(wchar_t ch) {
    unsigned int c = (unsigned int)ch;
    return (c >= 0x3400 && c <= 0x9FFF) ||
           (c >= 0xF900 && c <= 0xFAFF) ||
           (c >= 0x20000 && c <= 0x2FA1F);
}

bool IsAsciiPrintable(wchar_t ch) {
    return ch >= 32 && ch <= 126;
}

// ---------------- Texts ----------------

bool Texts::Load(const WString& path, WString& error) {
    values_.clear();
    error.clear();
    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(path, bytes, error, 4 * 1024 * 1024)) return false;
    WString text = DecodeBytes(bytes);
    if (text.empty()) {
        error = L"empty";
        return false;
    }

    WString section;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find(L'\n', pos);
        if (end == WString::npos) end = text.size();
        WString line = text.substr(pos, end - pos);
        pos = end + 1;
        line = Trim(line);
        if (line.empty() || line[0] == L';' || line[0] == L'#') {
            if (end == text.size()) break;
            continue;
        }
        if (line[0] == L'[' && line[line.size() - 1] == L']') {
            section = line.substr(1, line.size() - 2);
        } else {
            size_t eq = line.find(L'=');
            if (eq != WString::npos) {
                WString key = Trim(line.substr(0, eq));
                WString value = Trim(line.substr(eq + 1));
                values_[section + L"\x1f" + key] = value;
            }
        }
        if (end == text.size()) break;
    }
    return !values_.empty();
}

bool Texts::Has(const WString& section, const WString& key) const {
    return values_.find(section + L"\x1f" + key) != values_.end();
}

const WString& Texts::Get(const WString& section, const WString& key) const {
    static const WString empty;
    std::map<WString, WString>::const_iterator it =
        values_.find(section + L"\x1f" + key);
    if (it == values_.end()) return empty;
    return it->second;
}

WString Texts::Format(const WString& section, const WString& key,
                      const std::vector<WString>& args) const {
    WString t = Get(section, key);
    WString out;
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == L'%' && i + 1 < t.size() && t[i + 1] >= L'1' && t[i + 1] <= L'9') {
            size_t n = (size_t)(t[i + 1] - L'1');
            if (n < args.size()) out += args[n];
            i++;
        } else {
            out.push_back(t[i]);
        }
    }
    return out;
}

int Texts::GetInt(const WString& section, const WString& key, int fallback) const {
    const WString& v = Get(section, key);
    if (v.empty()) return fallback;
    return (int)wcstol(v.c_str(), NULL, 10);
}

void Texts::GetSection(const WString& section,
                       std::vector<std::pair<WString, WString> >& out) const {
    out.clear();
    WString prefix = section + L"\x1f";
    std::map<WString, WString>::const_iterator it =
        values_.lower_bound(prefix);
    while (it != values_.end() && StartsWith(it->first, prefix)) {
        out.push_back(std::make_pair(it->first.substr(prefix.size()), it->second));
        ++it;
    }
}
