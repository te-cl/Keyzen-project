/* Keyzen 打字课 — DeepSeek 请求
   Windows XP 没有 TLS 1.2，联网功能在 XP 上直接关闭。 */
#include "core.h"

#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 0x00000800
#endif

namespace {

std::string JsonEscapeUtf8(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 16);
    for (size_t i = 0; i < in.size(); ++i) {
        unsigned char c = (unsigned char)in[i];
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    wsprintfA(buf, "\\u%04x", (int)c);
                    out += buf;
                } else {
                    out += (char)c;
                }
        }
    }
    return out;
}

WString JsonStringAt(const std::string& json, size_t quotePos, bool& ok) {
    ok = false;
    if (quotePos >= json.size() || json[quotePos] != '"') return WString();
    WString out;
    size_t i = quotePos + 1;
    while (i < json.size()) {
        unsigned char c = (unsigned char)json[i];
        if (c == '"') {
            ok = true;
            return out;
        }
        if (c == '\\') {
            if (i + 1 >= json.size()) break;
            char e = json[i + 1];
            i += 2;
            switch (e) {
                case '"': out += L'"'; break;
                case '\\': out += L'\\'; break;
                case '/': out += L'/'; break;
                case 'b': out += L'\b'; break;
                case 'f': out += L'\f'; break;
                case 'n': out += L'\n'; break;
                case 'r': out += L'\r'; break;
                case 't': out += L'\t'; break;
                case 'u': {
                    if (i + 4 > json.size()) { i = json.size(); break; }
                    int cp = 0;
                    bool bad = false;
                    for (int k = 0; k < 4; ++k) {
                        char h = json[i + k];
                        int v = 0;
                        if (h >= '0' && h <= '9') v = h - '0';
                        else if (h >= 'a' && h <= 'f') v = h - 'a' + 10;
                        else if (h >= 'A' && h <= 'F') v = h - 'A' + 10;
                        else { bad = true; break; }
                        cp = cp * 16 + v;
                    }
                    if (bad) break;
                    out += (wchar_t)cp;
                    i += 4;
                    break;
                }
                default:
                    out += (wchar_t)e;
            }
            continue;
        }
        // UTF-8 字节，按首字节判断长度后整体解码。
        if (c < 0x80) {
            out += (wchar_t)c;
            ++i;
        } else {
            int len = 1;
            if ((c & 0xE0) == 0xC0) len = 2;
            else if ((c & 0xF0) == 0xE0) len = 3;
            else if ((c & 0xF8) == 0xF0) len = 4;
            if (i + (size_t)len > json.size()) len = 1;
            std::string piece = json.substr(i, (size_t)len);
            out += Utf8ToWide(piece);
            i += (size_t)len;
        }
    }
    return WString();
}

WString FindJsonString(const std::string& json, const std::string& key,
                       size_t start, bool& found) {
    found = false;
    std::string pat = "\"" + key + "\"";
    size_t pos = json.find(pat, start);
    if (pos == std::string::npos) return WString();
    pos += pat.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' ||
                                 json[pos] == '\r' || json[pos] == '\n')) ++pos;
    if (pos >= json.size() || json[pos] != ':') return WString();
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' ||
                                 json[pos] == '\r' || json[pos] == '\n')) ++pos;
    if (pos >= json.size() || json[pos] != '"') return WString();
    bool ok = false;
    WString value = JsonStringAt(json, pos, ok);
    found = ok;
    return value;
}

WString TryErrorMessage(const std::string& json) {
    bool found = false;
    WString msg = FindJsonString(json, "message", 0, found);
    if (found) return msg;
    return WString();
}

} // namespace

bool IsApiSupported() {
    OSVERSIONINFOW vi;
    memset(&vi, 0, sizeof(vi));
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (!GetVersionExW(&vi)) return false;
    return vi.dwMajorVersion >= 6; // Vista 起才有可用的 TLS 1.2
}

WString ParseDeepSeekContent(const std::string& jsonUtf8, bool& ok) {
    ok = false;
    if (jsonUtf8.empty()) return WString();
    size_t choices = jsonUtf8.find("\"choices\"");
    size_t start = (choices == std::string::npos) ? 0 : choices;
    size_t message = jsonUtf8.find("\"message\"", start);
    if (message != std::string::npos) start = message;
    bool found = false;
    WString content = FindJsonString(jsonUtf8, "content", start, found);
    if (!found) {
        content = FindJsonString(jsonUtf8, "content", 0, found);
    }
    if (!found) return WString();
    ok = true;
    return content;
}

WString BuildApiPrompt(const Texts& texts, const WString& topic,
                       const WString& language) {
    std::vector<WString> args;
    args.push_back(topic);
    WString lang = (language == L"zh") ? L"zh" : L"en";
    WString prompt = texts.Format(L"article.prompts", lang, args);
    if (prompt.empty()) {
        prompt = L"Write a short article about " + topic + L".";
    }
    return prompt;
}

ApiReply DeepSeekRequest(const WString& apiKey, const WString& prompt) {
    ApiReply rep;
    if (!IsApiSupported()) {
        rep.error = L"xp";
        return rep;
    }
    WString key = Trim(apiKey);
    while (!key.empty() && (key.find(L'\r') != WString::npos || key.find(L'\n') != WString::npos)) {
        key = ReplaceAll(key, L"\r", L"");
        key = ReplaceAll(key, L"\n", L"");
    }
    if (key.empty()) {
        rep.error = L"key";
        return rep;
    }

    HINTERNET session = WinHttpOpen(L"Keyzen/" KEYZEN_VERSION,
                                    WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME,
                                    WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        rep.error = L"network:" + IntToString((int)GetLastError());
        return rep;
    }
    WinHttpSetTimeouts(session, 15000, 15000, 30000, 30000);

    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
    WinHttpSetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS,
                     &protocols, sizeof(protocols));

    HINTERNET connect = WinHttpConnect(session, L"api.deepseek.com",
                                       INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connect) {
        rep.error = L"network:" + IntToString((int)GetLastError());
        WinHttpCloseHandle(session);
        return rep;
    }
    HINTERNET request = WinHttpOpenRequest(connect, L"POST", L"/chat/completions",
                                           NULL, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES,
                                           WINHTTP_FLAG_SECURE);
    if (!request) {
        rep.error = L"network:" + IntToString((int)GetLastError());
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return rep;
    }

    std::string promptUtf8 = WideToUtf8(prompt);
    std::string body;
    body += "{\"model\":\"deepseek-chat\",\"messages\":[{\"role\":\"user\",\"content\":\"";
    body += JsonEscapeUtf8(promptUtf8);
    body += "\"}],\"temperature\":0.8,\"max_tokens\":900,\"stream\":false}";

    WString headers = L"Content-Type: application/json\r\n";
    headers += L"Authorization: Bearer " + key + L"\r\n";
    headers += L"Accept-Encoding: identity\r\n";

    BOOL sent = WinHttpSendRequest(request, headers.c_str(), (DWORD)-1L,
                                   (LPVOID)body.data(), (DWORD)body.size(),
                                   (DWORD)body.size(), 0);
    if (!sent) {
        rep.error = L"network:" + IntToString((int)GetLastError());
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return rep;
    }
    if (!WinHttpReceiveResponse(request, NULL)) {
        rep.error = L"network:" + IntToString((int)GetLastError());
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return rep;
    }

    DWORD status = 0;
    DWORD statusLen = sizeof(status);
    WinHttpQueryHeaders(request,
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusLen,
                        WINHTTP_NO_HEADER_INDEX);
    rep.status = (int)status;

    std::string response;
    DWORD available = 0;
    while (WinHttpQueryDataAvailable(request, &available) && available > 0) {
        if (response.size() + available > 4 * 1024 * 1024) break;
        std::string chunk;
        chunk.resize(available);
        DWORD read = 0;
        if (!WinHttpReadData(request, &chunk[0], available, &read) || read == 0) break;
        chunk.resize(read);
        response += chunk;
    }

    if (status == 200) {
        bool ok = false;
        WString content = ParseDeepSeekContent(response, ok);
        if (ok && !Trim(content).empty()) {
            rep.ok = true;
            rep.text = Trim(content);
        } else {
            rep.error = L"json";
        }
    } else {
        WString msg = TryErrorMessage(response);
        if (msg.empty()) {
            rep.error = L"status:" + IntToString((int)status);
        } else {
            rep.error = msg;
        }
    }

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return rep;
}

namespace {

struct ApiJob {
    HWND hwnd;
    int id;
    WString key;
    WString prompt;
};

DWORD WINAPI ApiThreadProc(LPVOID param) {
    ApiJob* job = (ApiJob*)param;
    ApiReply* reply = new ApiReply(DeepSeekRequest(job->key, job->prompt));
    if (IsWindow(job->hwnd)) {
        PostMessageW(job->hwnd, KEYZEN_WM_API_DONE, (WPARAM)job->id, (LPARAM)reply);
    } else {
        delete reply;
    }
    delete job;
    return 0;
}

} // namespace

void StartDeepSeekRequest(HWND hwnd, int requestId, const WString& apiKey,
                          const WString& prompt) {
    ApiJob* job = new ApiJob;
    job->hwnd = hwnd;
    job->id = requestId;
    job->key = apiKey;
    job->prompt = prompt;
    HANDLE thread = CreateThread(NULL, 0, ApiThreadProc, job, 0, NULL);
    if (thread) {
        CloseHandle(thread);
    } else {
        ApiReply* reply = new ApiReply;
        reply->error = L"network:" + IntToString((int)GetLastError());
        if (IsWindow(hwnd)) {
            PostMessageW(hwnd, KEYZEN_WM_API_DONE, (WPARAM)requestId, (LPARAM)reply);
        } else {
            delete reply;
        }
        delete job;
    }
}
