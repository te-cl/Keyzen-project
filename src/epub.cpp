/* Keyzen 打字课 — EPUB 读取与 HTML 转纯文本
   ZIP 解压使用 miniz（MIT），只读取，不写压缩包。 */
#include "core.h"

#define MINIZ_HEADER_FILE_ONLY
#include "third_party/miniz.c"
#undef MINIZ_HEADER_FILE_ONLY

#include <cctype>

namespace {

WString LowerAscii(const WString& s) {
    return ToLower(s);
}

size_t FindCI(const WString& hay, const WString& needle, size_t start) {
    if (needle.empty()) return WString::npos;
    WString h = LowerAscii(hay);
    WString n = LowerAscii(needle);
    return h.find(n, start);
}

// 从一段标签里取属性，name 用小写。
WString FindAttr(const WString& tag, const WString& name) {
    WString low = LowerAscii(tag);
    WString key = name + L"=";
    size_t pos = 0;
    while ((pos = low.find(key, pos)) != WString::npos) {
        // 前面必须是空白，避免 data-id 命中 id。
        if (pos > 0) {
            wchar_t prev = low[pos - 1];
            if (prev != L' ' && prev != L'\t' && prev != L'\r' && prev != L'\n') {
                pos += key.size();
                continue;
            }
        }
        size_t v = pos + key.size();
        while (v < tag.size() && (tag[v] == L' ' || tag[v] == L'\t')) ++v;
        if (v >= tag.size()) return WString();
        wchar_t quote = tag[v];
        if (quote != L'"' && quote != L'\'') return WString();
        size_t end = tag.find(quote, v + 1);
        if (end == WString::npos) return WString();
        return tag.substr(v + 1, end - v - 1);
    }
    return WString();
}

WString PercentDecode(const WString& s) {
    // href 里的百分号是 UTF-8 字节，先还原成字节，再按 UTF-8 解码。
    std::string raw;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'%' && i + 2 < s.size()) {
            int hi = 0, lo = 0;
            wchar_t a = s[i + 1], b = s[i + 2];
            bool ok = true;
            if (a >= L'0' && a <= L'9') hi = a - L'0';
            else if (a >= L'a' && a <= L'f') hi = a - L'a' + 10;
            else if (a >= L'A' && a <= L'F') hi = a - L'A' + 10;
            else ok = false;
            if (b >= L'0' && b <= L'9') lo = b - L'0';
            else if (b >= L'a' && b <= L'f') lo = b - L'a' + 10;
            else if (b >= L'A' && b <= L'F') lo = b - L'A' + 10;
            else ok = false;
            if (ok) {
                raw += (char)(hi * 16 + lo);
                i += 2;
                continue;
            }
        }
        if (s[i] < 128) {
            raw += (char)s[i];
        } else {
            raw += WideToUtf8(WString(1, s[i]));
        }
    }
    return Utf8ToWide(raw);
}

WString NormalizeZipPath(const WString& path) {
    WString p = path;
    for (size_t i = 0; i < p.size(); ++i) if (p[i] == L'\\') p[i] = L'/';
    std::vector<WString> parts;
    size_t start = 0;
    while (start <= p.size()) {
        size_t slash = p.find(L'/', start);
        if (slash == WString::npos) slash = p.size();
        WString seg = p.substr(start, slash - start);
        if (seg == L"..") {
            if (!parts.empty()) parts.pop_back();
        } else if (!seg.empty() && seg != L".") {
            parts.push_back(seg);
        }
        if (slash == p.size()) break;
        start = slash + 1;
    }
    WString out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) out += L"/";
        out += parts[i];
    }
    return out;
}

struct ZipFile {
    mz_zip_archive zip;
    bool open;

    ZipFile() : open(false) { memset(&zip, 0, sizeof(zip)); }
    ~ZipFile() { Close(); }

    bool Open(const std::vector<unsigned char>& bytes) {
        Close();
        if (bytes.empty()) return false;
        open = mz_zip_reader_init_mem(&zip, &bytes[0], bytes.size(), 0) != 0;
        return open;
    }
    void Close() {
        if (open) {
            mz_zip_reader_end(&zip);
            memset(&zip, 0, sizeof(zip));
            open = false;
        }
    }
    int Locate(const WString& name) const {
        if (!open) return -1;
        std::string u = WideToUtf8(name);
        int index = (int)mz_zip_reader_locate_file((mz_zip_archive*)&zip, u.c_str(), NULL, 0);
        return index >= 0 ? index : -1;
    }
    bool ReadIndex(int index, std::string& out) const {
        if (!open || index < 0) return false;
        size_t size = 0;
        void* data = mz_zip_reader_extract_to_heap((mz_zip_archive*)&zip,
                                                   (mz_uint)index, &size, 0);
        if (!data) return false;
        out.assign((const char*)data, size);
        mz_free(data);
        return true;
    }
    bool Read(const WString& name, std::string& out) const {
        return ReadIndex(Locate(name), out);
    }
    int Count() const {
        if (!open) return 0;
        return (int)mz_zip_reader_get_num_files((mz_zip_archive*)&zip);
    }
    WString Name(int index) const {
        char buf[2048];
        if (!open) return WString();
        UINT n = mz_zip_reader_get_filename((mz_zip_archive*)&zip, (mz_uint)index,
                                            buf, sizeof(buf));
        if (n == 0) return WString();
        return Utf8ToWide(std::string(buf));
    }
};

WString DecodeEntities(const WString& s) {
    WString out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != L'&') {
            out += s[i];
            continue;
        }
        size_t semi = s.find(L';', i + 1);
        if (semi == WString::npos || semi - i > 14) {
            out += s[i];
            continue;
        }
        WString ent = s.substr(i + 1, semi - i - 1);
        WString low = LowerAscii(ent);
        bool ok = true;
        if (low == L"nbsp") out += L' ';
        else if (low == L"amp") out += L'&';
        else if (low == L"lt") out += L'<';
        else if (low == L"gt") out += L'>';
        else if (low == L"quot") out += L'"';
        else if (low == L"apos") out += L'\'';
        else if (low.size() > 1 && low[0] == L'#') {
            long cp = 0;
            if (low[1] == L'x' || low[1] == L'X') {
                cp = wcstol(low.c_str() + 2, NULL, 16);
            } else {
                cp = wcstol(low.c_str() + 1, NULL, 10);
            }
            if (cp > 0 && cp <= 0xFFFF) out += (wchar_t)cp;
            else ok = false;
        } else {
            ok = false;
        }
        if (ok) i = semi;
        else out += s[i];
    }
    return out;
}

bool IsBlockTag(const WString& tag) {
    WString t = tag;
    while (!t.empty() && (t[0] == L'/' || t[0] == L' ')) t.erase(0, 1);
    size_t sp = t.find(L' ');
    if (sp != WString::npos) t = t.substr(0, sp);
    size_t gt = t.find(L'>');
    if (gt != WString::npos) t = t.substr(0, gt);
    while (!t.empty() && t[t.size() - 1] == L'/') t.erase(t.size() - 1);
    return t == L"p" || t == L"div" || t == L"br" || t == L"li" ||
           t == L"tr" || t == L"h1" || t == L"h2" || t == L"h3" ||
           t == L"h4" || t == L"h5" || t == L"h6" ||
           t == L"blockquote" || t == L"section" || t == L"article";
}

} // namespace

WString HtmlToText(const WString& html) {
    WString out;
    size_t i = 0;
    while (i < html.size()) {
        if (html[i] != L'<') {
            out += html[i++];
            continue;
        }
        if (html.compare(i, 4, L"<!--") == 0) {
            size_t end = html.find(L"-->", i + 4);
            i = (end == WString::npos) ? html.size() : end + 3;
            continue;
        }
        size_t end = html.find(L'>', i + 1);
        if (end == WString::npos) break;
        WString tag = html.substr(i + 1, end - i - 1);
        WString low = LowerAscii(tag);
        if (low.compare(0, 6, L"script") == 0 || low.compare(0, 5, L"style") == 0) {
            WString close = (low[0] == L's' && low.size() > 1 && low[1] == L'c')
                                ? L"</script" : L"</style";
            size_t closePos = FindCI(html, close, end + 1);
            if (closePos == WString::npos) {
                i = html.size();
            } else {
                size_t closeEnd = html.find(L'>', closePos);
                i = (closeEnd == WString::npos) ? html.size() : closeEnd + 1;
            }
            continue;
        }
        if (IsBlockTag(tag)) {
            if (!out.empty() && out[out.size() - 1] != L'\n') out += L'\n';
        }
        i = end + 1;
    }

    out = DecodeEntities(out);
    out = ReplaceAll(out, L"\r\n", L"\n");
    out = ReplaceAll(out, L"\r", L"\n");

    // 压缩空白，保留段落。
    WString clean;
    bool lastSpace = false;
    int newlines = 0;
    for (size_t k = 0; k < out.size(); ++k) {
        wchar_t ch = out[k];
        if (ch == L'\n') {
            if (newlines < 2) clean += L'\n';
            ++newlines;
            lastSpace = false;
        } else if (ch == L' ' || ch == L'\t') {
            if (!lastSpace && !clean.empty() && clean[clean.size() - 1] != L'\n') {
                clean += L' ';
                lastSpace = true;
            }
        } else {
            clean += ch;
            lastSpace = false;
            newlines = 0;
        }
    }
    return Trim(clean);
}

bool LoadEpubFile(const WString& path, WString& out, WString& error) {
    out.clear();
    error.clear();

    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(path, bytes, error, KEYZEN_MAX_FILE)) return false;
    ZipFile zip;
    if (!zip.Open(bytes)) {
        error = L"zip";
        return false;
    }

    // 1. container.xml 找 OPF
    WString opfPath;
    std::string containerBytes;
    if (zip.Read(L"META-INF/container.xml", containerBytes)) {
        WString container = Utf8ToWide(containerBytes);
        size_t pos = FindCI(container, L"<rootfile", 0);
        if (pos != WString::npos) {
            size_t end = container.find(L'>', pos);
            if (end != WString::npos) {
                opfPath = FindAttr(container.substr(pos, end - pos), L"full-path");
            }
        }
    }
    if (opfPath.empty()) {
        for (int i = 0; i < zip.Count(); ++i) {
            WString name = zip.Name(i);
            if (name.size() > 4) {
                WString low = LowerAscii(name);
                if (low.substr(low.size() - 4) == L".opf") {
                    opfPath = name;
                    break;
                }
            }
        }
    }
    if (opfPath.empty()) {
        error = L"no opf";
        return false;
    }

    std::string opfBytes;
    if (!zip.Read(opfPath, opfBytes)) {
        error = L"no opf data";
        return false;
    }
    WString opf = Utf8ToWide(opfBytes);
    WString baseDir = PathDirName(opfPath);

    // 2. manifest: id -> href
    std::map<WString, WString> manifest;
    std::map<WString, WString> media;
    size_t pos = 0;
    while ((pos = FindCI(opf, L"<item", pos)) != WString::npos) {
        wchar_t after = (pos + 5 < opf.size()) ? opf[pos + 5] : L'>';
        if (after != L' ' && after != L'\t' && after != L'\r' &&
            after != L'\n' && after != L'>') {
            pos += 5;
            continue;
        }
        size_t end = opf.find(L'>', pos);
        if (end == WString::npos) break;
        WString tag = opf.substr(pos, end - pos);
        WString id = FindAttr(tag, L"id");
        WString href = FindAttr(tag, L"href");
        WString type = FindAttr(tag, L"media-type");
        if (!id.empty() && !href.empty()) {
            manifest[id] = href;
            media[id] = type;
        }
        pos = end + 1;
    }

    // 3. spine 顺序
    std::vector<WString> order;
    size_t spine = FindCI(opf, L"<spine", 0);
    if (spine != WString::npos) {
        size_t p = spine;
        while ((p = FindCI(opf, L"<itemref", p)) != WString::npos) {
            size_t end = opf.find(L'>', p);
            if (end == WString::npos) break;
            WString tag = opf.substr(p, end - p);
            WString idref = FindAttr(tag, L"idref");
            if (!idref.empty()) {
                std::map<WString, WString>::iterator it = manifest.find(idref);
                if (it != manifest.end()) order.push_back(it->second);
            }
            p = end + 1;
        }
    }
    if (order.empty()) {
        for (std::map<WString, WString>::iterator it = manifest.begin();
             it != manifest.end(); ++it) {
            WString type = media[it->first];
            WString href = it->second;
            WString low = LowerAscii(href);
            if (type == L"application/xhtml+xml" ||
                (low.size() > 6 && (low.substr(low.size() - 6) == L".xhtml" ||
                                    low.substr(low.size() - 5) == L".html"))) {
                order.push_back(href);
            }
        }
    }

    WString combined;
    for (size_t k = 0; k < order.size() && combined.size() < 400000; ++k) {
        WString href = order[k];
        size_t hash = href.find(L'#');
        if (hash != WString::npos) href = href.substr(0, hash);
        if (href.empty()) continue;
        WString decoded = PercentDecode(href);
        WString full;
        if (!decoded.empty() && decoded[0] == L'/') {
            full = NormalizeZipPath(decoded.substr(1));
        } else {
            full = NormalizeZipPath(baseDir.empty() ? decoded : baseDir + L"/" + decoded);
        }
        std::string chapter;
        if (!zip.Read(full, chapter)) {
            continue;
        }
        WString text = HtmlToText(Utf8ToWide(chapter));
        text = Trim(text);
        if (text.empty()) continue;
        if (!combined.empty()) combined += L"\n\n";
        combined += text;
    }

    // 4. spine 失败时，扫所有 xhtml。
    if (combined.empty()) {
        std::vector<WString> names;
        for (int i = 0; i < zip.Count(); ++i) {
            WString name = zip.Name(i);
            WString low = LowerAscii(name);
            if (low.size() > 6 &&
                (low.substr(low.size() - 6) == L".xhtml" ||
                 low.substr(low.size() - 5) == L".html" ||
                 low.substr(low.size() - 4) == L".htm")) {
                names.push_back(name);
            }
        }
        std::sort(names.begin(), names.end());
        for (size_t k = 0; k < names.size() && combined.size() < 400000; ++k) {
            std::string chapter;
            if (!zip.Read(names[k], chapter)) continue;
            WString text = HtmlToText(Utf8ToWide(chapter));
            text = Trim(text);
            if (text.empty()) continue;
            if (!combined.empty()) combined += L"\n\n";
            combined += text;
        }
    }

    if (combined.empty()) {
        error = L"no text";
        return false;
    }
    out = combined;
    return true;
}
