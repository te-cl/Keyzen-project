/* Keyzen 打字课 — 公共头文件
   目标：Win32 / GDI，C++98 可编译，Windows XP 起可用。 */
#ifndef KEYZEN_CORE_H
#define KEYZEN_CORE_H

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif
#ifndef WINVER
#define WINVER 0x0501
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <winhttp.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <ctime>

#define KEYZEN_VERSION      L"1.1.0"
#define KEYZEN_VERSION_ANSI "1.1.0"
#define KEYZEN_APP_CLASS    L"KeyzenMainWindow"
#define KEYZEN_MAX_FILE     (8 * 1024 * 1024)
#define KEYZEN_MAX_ARTICLE  12000
#define KEYZEN_WM_API_DONE  (WM_APP + 21)

typedef std::wstring WString;

// ---------- 编码与文件 ----------
std::string WideToUtf8(const WString& s);
WString Utf8ToWide(const std::string& s);
WString AnsiToWide(const std::string& s);
std::string WideToAnsi(const WString& s);
WString DecodeBytes(const std::vector<unsigned char>& bytes);
bool ReadFileBytes(const WString& path, std::vector<unsigned char>& out,
                   WString& error, size_t limitBytes = KEYZEN_MAX_FILE);
bool FileExists(const WString& path);
WString GetExeDir();
WString PathJoin(const WString& a, const WString& b);
WString PathDirName(const WString& path);
WString ToLower(const WString& s);
WString Trim(const WString& s);
bool StartsWith(const WString& s, const WString& prefix);
std::vector<WString> Split(const WString& s, wchar_t sep);
WString ReplaceAll(WString s, const WString& from, const WString& to);
WString IntToString(int value);
WString FormatDateYmd(const SYSTEMTIME& st);
bool IsCjk(wchar_t ch);
bool IsAsciiPrintable(wchar_t ch);

// ---------- 文本总表 ----------
class Texts {
public:
    bool Load(const WString& path, WString& error);
    bool Has(const WString& section, const WString& key) const;
    const WString& Get(const WString& section, const WString& key) const;
    WString Format(const WString& section, const WString& key,
                   const std::vector<WString>& args) const;
    int GetInt(const WString& section, const WString& key, int fallback) const;
    void GetSection(const WString& section,
                    std::vector<std::pair<WString, WString> >& out) const;

private:
    std::map<WString, WString> values_;
};

// ---------- 课程 ----------
struct Lesson {
    int index;
    WString title;
    WString tip;
    WString keys;
    WString newKeys;
    std::vector<WString> words;
    int target;
    double wordBias;
    Lesson() : index(0), target(60), wordBias(0.68) {}
};

bool LoadLessons(const Texts& texts, std::vector<Lesson>& out, WString& error);
WString GenerateCourseText(const Lesson& lesson, unsigned int seed);
std::vector<WString> SplitPages(const WString& text, size_t maxChars);

// ---------- 单词表 ----------
struct WordPair {
    WString text;
    WString meaning;
};
bool LoadWordPairs(const Texts& texts, const WString& section,
                   std::vector<WordPair>& out);

// ---------- 拼音 ----------
class PinyinDict {
public:
    bool Load(const WString& dataPath, const Texts& texts, WString& error);
    WString Convert(const WString& raw, int& chineseCount, int& skipped,
                    size_t maxChars) const;

private:
    std::map<wchar_t, WString> chars_;
    std::vector<std::pair<WString, WString> > phrases_;
    WString Lookup(wchar_t ch) const;
};

// ---------- 文章 ----------
bool LoadTxtFile(const WString& path, WString& out, WString& error);
bool LoadEpubFile(const WString& path, WString& out, WString& error);
WString HtmlToText(const WString& html);

// ---------- 打字会话 ----------
class TypingSession {
public:
    TypingSession();
    void Reset(const WString& target);
    bool Type(wchar_t ch);
    void Pause();
    void Resume();
    void FinishNow();
    void Tick();

    const WString& Target() const { return target_; }
    size_t Index() const { return index_; }
    bool Started() const { return started_; }
    bool Finished() const { return finished_; }
    bool Paused() const { return paused_; }
    int Errors() const { return errors_; }
    int Wpm() const;
    int Accuracy() const;
    DWORD ElapsedMs() const;
    WString Expected() const;
    std::vector<std::pair<wchar_t, int> > WrongKeys() const;

private:
    WString target_;
    size_t index_;
    int errors_;
    bool started_;
    bool finished_;
    bool paused_;
    DWORD startTick_;
    DWORD endTick_;
    DWORD pausedTotal_;
    DWORD pauseTick_;
    std::map<wchar_t, int> wrong_;
};

// ---------- 弹幕游戏 ----------
struct Bullet {
    WString text;
    WString meaning;
    float x;       // 0..1，横向位置
    float y;       // 0..1，纵向位置
    bool alive;
};

class BulletGame {
public:
    BulletGame();
    void Start(const std::vector<WordPair>& words, int mode, int difficulty,
               unsigned int seed);
    void Update(float dt);
    void TypeChar(wchar_t ch);
    void ClearInput();
    void SetPaused(bool paused) { paused_ = paused; }
    bool Paused() const { return paused_; }

    const std::vector<Bullet>& Bullets() const { return bullets_; }
    const WString& Input() const { return input_; }
    int Target() const { return target_; }
    bool Over() const { return over_; }
    int Score() const { return score_; }
    int Combo() const { return combo_; }
    int Lives() const { return lives_; }
    int Killed() const { return killed_; }
    int Errors() const { return errors_; }
    int Wpm() const;
    int Accuracy() const;
    float Flash() const { return flash_; }
    bool JustMissed() const { return justMissed_; }
    void ClearJustMissed() { justMissed_ = false; }

private:
    int FindBest(const WString& prefix) const;
    void Spawn();
    int DifficultyMaxLen() const;
    float DifficultySpeed() const;
    float DifficultyInterval() const;
    int DifficultyMaxBullets() const;

    std::vector<WordPair> words_;
    std::vector<Bullet> bullets_;
    WString input_;
    int target_;
    int mode_;
    int difficulty_;
    int lives_;
    int score_;
    int combo_;
    int maxCombo_;
    int killed_;
    int errors_;
    int correctChars_;
    int totalKeys_;
    float spawnTimer_;
    DWORD startTick_;
    bool started_;
    bool paused_;
    bool over_;
    float flash_;
    bool justMissed_;
    unsigned int rng_;
};

// ---------- DeepSeek ----------
struct ApiReply {
    bool ok;
    WString text;
    WString error;
    int status;
    ApiReply() : ok(false), status(0) {}
};

bool IsApiSupported();
ApiReply DeepSeekRequest(const WString& apiKey, const WString& prompt);
WString ParseDeepSeekContent(const std::string& jsonUtf8, bool& ok);
WString BuildApiPrompt(const Texts& texts, const WString& topic,
                       const WString& language);
void StartDeepSeekRequest(HWND hwnd, int requestId, const WString& apiKey,
                          const WString& prompt);

#endif // KEYZEN_CORE_H
