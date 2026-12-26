/* Keyzen 打字课 - 主程序：窗口、界面、交互 */
#include "core.h"
#include "race.h"

#include <cctype>

// ---------------- 视图与动作 ----------------
enum View {
    VIEW_HOME = 0,
    VIEW_COURSE,
    VIEW_TYPING,
    VIEW_RESULT,
    VIEW_ARTICLE,
    VIEW_GAME_MENU,
    VIEW_GAME_PLAY,
    VIEW_GAME_OVER,
    VIEW_RACE_MENU,
    VIEW_RACE_LOBBY,
    VIEW_RACE_PLAY,
    VIEW_RACE_RESULT,
    VIEW_SETTINGS,
    VIEW_HELP
};

enum Action {
    A_NONE = 0,
    A_BRAND = 1,
    A_NAV_HOME,
    A_NAV_COURSE,
    A_NAV_ARTICLE,
    A_NAV_GAME,
    A_NAV_RACE,
    A_NAV_SETTINGS,
    A_NAV_HELP,
    A_BACK,
    A_CONTINUE,
    A_HOME_ARTICLE,
    A_HOME_GAME,
    A_LESSON_BASE = 100,
    A_RESULT_RETRY = 200,
    A_RESULT_NEXT,
    A_RESULT_HOME,
    A_RESULT_NEW_ARTICLE,
    A_ARTICLE_TXT = 300,
    A_ARTICLE_EPUB,
    A_ARTICLE_CLIP,
    A_ARTICLE_SAMPLE,
    A_ARTICLE_START,
    A_ARTICLE_GENERATE,
    A_ARTICLE_KEY,
    A_API_TOPIC_BASE = 330,
    A_API_LANG_ZH,
    A_API_LANG_EN,
    A_GAME_MODE_EN = 400,
    A_GAME_MODE_PY,
    A_GAME_DIFF_BASE = 410,
    A_GAME_START = 420,
    A_GAME_RESTART,
    A_GAME_MENU,
    A_SET_KEYBOARD = 500,
    A_SET_HINTS,
    A_SET_RESET,
    A_TYPING_BACK = 520,
    A_TYPING_RESTART,
    A_RACE_HOST = 600,
    A_RACE_JOIN,
    A_RACE_IP,
    A_RACE_START,
    A_RACE_LEAVE,
    A_RACE_MENU
};

// ---------------- 全局状态 ----------------
struct Hotspot {
    RECT rect;
    int id;
    bool enabled;
};

struct AppState {
    HINSTANCE instance;
    HWND hwnd;
    int width;
    int height;
    float scale;
    View view;
    View returnView;
    int hover;
    int pressed;
    bool mouseDown;
    bool active;

    Texts texts;
    PinyinDict pinyin;
    bool pinyinReady;
    std::vector<Lesson> lessons;
    std::vector<WordPair> gameEn;
    std::vector<WordPair> gamePy;
    std::vector<WString> topics;

    bool passed[64];
    int bestWpm[64];
    bool showKeyboard;
    bool showHints;
    WString lastDate;
    int streak;
    int totalSeconds;
    WString progressPath;

    // 打字
    TypingSession typing;
    int typingMode; // 0 课程，1 文章
    int currentLesson;
    WString typingTitle;
    WString typingKicker;
    DWORD flashUntil;
    bool capsWarned;
    WString statusText;
    DWORD statusUntil;
    bool statusError;

    // 文章
    WString articleRaw;
    WString articleText;
    std::vector<WString> articlePages;
    int articlePage;
    int articleChinese;
    int articleSkipped;
    bool articleTruncated;
    WString articleName;
    WString articleStatus;
    bool articleStatusError;

    // API
    WString apiKey;
    int apiTopic;
    int apiLang; // 0 中文，1 英文
    bool apiKeyActive;
    bool apiBusy;
    int apiRequestId;
    WString apiStatus;
    bool apiStatusError;

    // 结果
    int resWpm;
    int resAccuracy;
    int resErrors;
    DWORD resTime;
    bool resPassed;
    bool resCompleted;
    int resMode;
    std::vector<std::pair<wchar_t, int> > resWeak;

    // 游戏
    BulletGame game;
    int gameMode;
    int gameDifficulty;
    DWORD lastGameTick;
    bool gameFocusPaused;

    // 联机比赛
    RaceNet race;
    WString raceName;
    WString raceIp;
    WString raceLocalIp;
    WString raceStatus;
    WString raceText;
    std::vector<RacePlayer> racePlayers;
    TypingSession raceTyping;
    bool raceStarted;
    bool raceLocalDone;
    bool raceWinnerSeen;
    bool raceIpActive;
    bool raceHostFlag;
    int raceWinnerId;
    DWORD raceStartAt;
    DWORD raceWinnerAt;
    DWORD raceLastSend;
    int homeFocus;

    // 设置
    bool resetArmed;
    DWORD resetArmUntil;
};

static AppState g;
static std::vector<Hotspot> g_hotspots;
static std::map<int, HFONT> g_fonts;
static HBITMAP g_backBitmap = NULL;
static HDC g_backDC = NULL;
static int g_backW = 0;
static int g_backH = 0;
static WString g_uiFace;
static WString g_monoFace;

static void ShowView(View view);
static void StartLesson(int index);
static void StartArticle();
static void FinishTyping();
static void StartGame();
static void FinishGame();
static void DrawFrame(HDC dc);
static void RefreshRace();
static void BeginRace(const WString& text);
static void DrawRaceMenu(HDC dc);
static void DrawRaceLobby(HDC dc);
static void DrawRacePlay(HDC dc);
static void DrawRaceResult(HDC dc);

// 配色
static const COLORREF C_BG = RGB(246, 241, 232);
static const COLORREF C_SURFACE = RGB(255, 253, 248);
static const COLORREF C_SURFACE2 = RGB(249, 245, 236);
static const COLORREF C_INK = RGB(33, 36, 40);
static const COLORREF C_SOFT = RGB(88, 82, 73);
static const COLORREF C_MUTED = RGB(122, 113, 100);
static const COLORREF C_LINE = RGB(229, 219, 202);
static const COLORREF C_ACCENT = RGB(15, 118, 110);
static const COLORREF C_ACCENT_DARK = RGB(9, 84, 79);
static const COLORREF C_ACCENT_SOFT = RGB(216, 236, 231);
static const COLORREF C_RED = RGB(185, 28, 28);
static const COLORREF C_RED_SOFT = RGB(253, 233, 228);
static const COLORREF C_GOLD = RGB(180, 83, 9);
static const COLORREF C_GAME_BG = RGB(16, 29, 33);
static const COLORREF C_GAME_LINE = RGB(35, 54, 58);
static const COLORREF C_GAME_TEXT = RGB(236, 241, 235);
static const COLORREF C_GAME_DIM = RGB(118, 145, 143);

// ---------------- 小工具 ----------------
static int S(int v) {
    int out = (int)((float)v * g.scale + 0.5f);
    return out < 1 ? 1 : out;
}

static RECT R(int x, int y, int w, int h) {
    RECT r;
    r.left = x;
    r.top = y;
    r.right = x + w;
    r.bottom = y + h;
    return r;
}

static WString T(const WString& section, const WString& key) {
    const WString& v = g.texts.Get(section, key);
    if (!v.empty()) return v;
    return L"[" + section + L"." + key + L"]";
}

static WString TF(const WString& section, const WString& key,
                  const std::vector<WString>& args) {
    WString v = g.texts.Format(section, key, args);
    if (!v.empty()) return v;
    return L"[" + section + L"." + key + L"]";
}

static std::vector<WString> Args2(const WString& a, const WString& b) {
    std::vector<WString> out;
    out.push_back(a);
    out.push_back(b);
    return out;
}

static HFONT GetFont(int px, bool bold, bool mono);

static void UseFont(HDC dc, HFONT font) {
    if (font) SelectObject(dc, font);
}

static int TextWidth(HDC dc, const WString& text, HFONT font) {
    if (text.empty()) return 0;
    UseFont(dc, font);
    SIZE sz;
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &sz);
    return sz.cx;
}

static void Fill(HDC dc, RECT r, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &r, brush);
    DeleteObject(brush);
}

static void RoundFill(HDC dc, RECT r, int radius, COLORREF fill, COLORREF border) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void RoundOutline(HDC dc, RECT r, int radius, COLORREF border, int style) {
    HPEN pen = CreatePen(style, 1, border);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

static void DrawTextRect(HDC dc, const WString& text, RECT r, HFONT font,
                         COLORREF color, UINT flags) {
    UseFont(dc, font);
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, text.c_str(), (int)text.size(), &r, flags | DT_NOPREFIX);
}

static void DrawLine(HDC dc, int x1, int y1, int x2, int y2, COLORREF color) {
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);
    SelectObject(dc, old);
    DeleteObject(pen);
}

static COLORREF FingerColor(wchar_t ch) {
    if (ch >= L'A' && ch <= L'Z') ch = (wchar_t)(ch - L'A' + L'a');
    if (ch == L' ' || ch == 0) return RGB(71, 85, 105);
    if (ch == L'1' || ch == L'`') return RGB(154, 52, 18);
    if (ch == L'2') return RGB(133, 77, 14);
    if (ch == L'3') return RGB(21, 128, 61);
    if (ch == L'4' || ch == L'5') return RGB(29, 78, 216);
    if (ch == L'6' || ch == L'7') return RGB(15, 118, 110);
    if (ch == L'8') return RGB(109, 40, 217);
    if (ch == L'9') return RGB(190, 24, 93);
    if (ch == L'0' || ch == L'-' || ch == L'=' || ch == L'[' ||
        ch == L']' || ch == L'\\' || ch == L'\'') return RGB(153, 27, 27);
    if (ch == L'q' || ch == L'a' || ch == L'z') return RGB(154, 52, 18);
    if (ch == L'w' || ch == L's' || ch == L'x') return RGB(133, 77, 14);
    if (ch == L'e' || ch == L'd' || ch == L'c') return RGB(21, 128, 61);
    if (ch == L'r' || ch == L'f' || ch == L'v' || ch == L't' ||
        ch == L'g' || ch == L'b') return RGB(29, 78, 216);
    if (ch == L'y' || ch == L'h' || ch == L'n' || ch == L'u' ||
        ch == L'j' || ch == L'm') return RGB(15, 118, 110);
    if (ch == L'i' || ch == L'k' || ch == L',') return RGB(109, 40, 217);
    if (ch == L'o' || ch == L'l' || ch == L'.') return RGB(190, 24, 93);
    if (ch == L'p' || ch == L';' || ch == L'/') return RGB(153, 27, 27);
    return RGB(71, 85, 105);
}

static WString FingerName(wchar_t ch) {
    if (ch >= L'A' && ch <= L'Z') ch = (wchar_t)(ch - L'A' + L'a');
    WString id = L"li";
    if (ch == L' ') id = L"thumb";
    else if (ch == L'1' || ch == L'`' || ch == L'q' || ch == L'a' || ch == L'z') id = L"lp";
    else if (ch == L'2' || ch == L'w' || ch == L's' || ch == L'x') id = L"lr";
    else if (ch == L'3' || ch == L'e' || ch == L'd' || ch == L'c') id = L"lm";
    else if (ch == L'4' || ch == L'5' || ch == L'r' || ch == L'f' ||
             ch == L'v' || ch == L't' || ch == L'g' || ch == L'b') id = L"li";
    else if (ch == L'6' || ch == L'7' || ch == L'y' || ch == L'h' ||
             ch == L'n' || ch == L'u' || ch == L'j' || ch == L'm') id = L"ri";
    else if (ch == L'8' || ch == L'i' || ch == L'k' || ch == L',') id = L"rm";
    else if (ch == L'9' || ch == L'o' || ch == L'l' || ch == L'.') id = L"rr";
    else if (ch == L'0' || ch == L'-' || ch == L'=' || ch == L'[' ||
             ch == L']' || ch == L'\\' || ch == L'\'' ||
             ch == L'p' || ch == L';' || ch == L'/') id = L"rp";
    return T(L"help", L"finger." + id);
}

static WString DisplayChar(wchar_t ch) {
    if (ch == L' ') return T(L"typing", L"space");
    WString s(1, ch);
    if (ch >= L'a' && ch <= L'z') {
        s[0] = (wchar_t)(ch - L'a' + L'A');
    }
    return s;
}

// 需要 Shift 的字符，返回对应的基准键。
static bool ShiftBase(wchar_t ch, wchar_t& base) {
    if (ch >= L'A' && ch <= L'Z') {
        base = (wchar_t)(ch - L'A' + L'a');
        return true;
    }
    switch (ch) {
        case L'!': base = L'1'; return true;
        case L'@': base = L'2'; return true;
        case L'#': base = L'3'; return true;
        case L'$': base = L'4'; return true;
        case L'%': base = L'5'; return true;
        case L'^': base = L'6'; return true;
        case L'&': base = L'7'; return true;
        case L'*': base = L'8'; return true;
        case L'(': base = L'9'; return true;
        case L')': base = L'0'; return true;
        case L'_': base = L'-'; return true;
        case L'+': base = L'='; return true;
        case L'{': base = L'['; return true;
        case L'}': base = L']'; return true;
        case L'|': base = L'\\'; return true;
        case L':': base = L';'; return true;
        case L'"': base = L'\''; return true;
        case L'<': base = L','; return true;
        case L'>': base = L'.'; return true;
        case L'?': base = L'/'; return true;
        case L'~': base = L'`'; return true;
        default: return false;
    }
}

static WString FormatClock(DWORD ms) {
    DWORD sec = ms / 1000;
    DWORD m = sec / 60;
    DWORD s = sec % 60;
    wchar_t buf[32];
    wsprintfW(buf, L"%d:%02d", (int)m, (int)s);
    return WString(buf);
}

static WString FormatDuration(int totalSeconds) {
    if (totalSeconds <= 0) return T(L"stats", L"none");
    if (totalSeconds < 60) return T(L"stats", L"under_minute");
    int minutes = totalSeconds / 60;
    if (minutes < 60) {
        std::vector<WString> a;
        a.push_back(IntToString(minutes));
        return TF(L"stats", L"minutes", a);
    }
    std::vector<WString> a;
    a.push_back(IntToString(minutes / 60));
    a.push_back(IntToString(minutes % 60));
    return TF(L"stats", L"hours", a);
}

// ---------------- 字体 ----------------
static HFONT GetFont(int px, bool bold, bool mono) {
    if (px < 8) px = 8;
    int key = px * 10 + (bold ? 1 : 0) + (mono ? 2 : 0);
    std::map<int, HFONT>::iterator it = g_fonts.find(key);
    if (it != g_fonts.end()) return it->second;

    const WString& face = mono ? g_monoFace : g_uiFace;
    HFONT font = CreateFontW(-px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL,
                             FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                             face.c_str());
    if (!font) {
        font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    }
    g_fonts[key] = font;
    return font;
}

// ---------------- 进度 ----------------
static WString GetAppDataDir() {
    wchar_t buf[MAX_PATH];
    buf[0] = 0;
    DWORD n = GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        return WString(buf);
    }
    buf[0] = 0;
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL,
                                   SHGFP_TYPE_CURRENT, buf))) {
        WString dir(buf);
        if (dir.size() > 2) return dir;
    }
    return GetExeDir();
}

static void PrepareProgressPath() {
    WString base = GetAppDataDir();
    WString dir = PathJoin(base, L"Keyzen");
    CreateDirectoryW(dir.c_str(), NULL);
    if (GetFileAttributesW(dir.c_str()) == INVALID_FILE_ATTRIBUTES) {
        dir = GetExeDir();
    }
    g.progressPath = PathJoin(dir, L"progress.ini");
}

static void LoadProgress() {
    memset(g.passed, 0, sizeof(g.passed));
    memset(g.bestWpm, 0, sizeof(g.bestWpm));
    g.showKeyboard = true;
    g.showHints = true;
    g.lastDate.clear();
    g.streak = 0;
    g.totalSeconds = 0;

    if (g.progressPath.empty()) return;
    for (size_t i = 0; i < g.lessons.size() && i < 64; ++i) {
        WString section = WString(L"lesson.") + IntToString((int)i + 1);
        g.passed[i] = GetPrivateProfileIntW(section.c_str(), L"passed", 0,
                                           g.progressPath.c_str()) != 0;
        g.bestWpm[i] = GetPrivateProfileIntW(section.c_str(), L"best", 0,
                                            g.progressPath.c_str());
    }
    g.showKeyboard = GetPrivateProfileIntW(L"settings", L"keyboard", 1,
                                           g.progressPath.c_str()) != 0;
    g.showHints = GetPrivateProfileIntW(L"settings", L"hints", 1,
                                        g.progressPath.c_str()) != 0;
    g.streak = GetPrivateProfileIntW(L"stats", L"streak", 0,
                                     g.progressPath.c_str());
    g.totalSeconds = GetPrivateProfileIntW(L"stats", L"seconds", 0,
                                           g.progressPath.c_str());
    wchar_t buf[64];
    buf[0] = 0;
    GetPrivateProfileStringW(L"stats", L"lastdate", L"", buf, 64,
                             g.progressPath.c_str());
    g.lastDate = buf;
}

static void SaveProgress() {
    if (g.progressPath.empty()) return;
    for (size_t i = 0; i < g.lessons.size() && i < 64; ++i) {
        WString section = WString(L"lesson.") + IntToString((int)i + 1);
        WritePrivateProfileStringW(section.c_str(), L"passed",
                                   g.passed[i] ? L"1" : L"0",
                                   g.progressPath.c_str());
        WritePrivateProfileStringW(section.c_str(), L"best",
                                   IntToString(g.bestWpm[i]).c_str(),
                                   g.progressPath.c_str());
    }
    WritePrivateProfileStringW(L"settings", L"keyboard",
                               g.showKeyboard ? L"1" : L"0",
                               g.progressPath.c_str());
    WritePrivateProfileStringW(L"settings", L"hints",
                               g.showHints ? L"1" : L"0",
                               g.progressPath.c_str());
    WritePrivateProfileStringW(L"stats", L"streak",
                               IntToString(g.streak).c_str(),
                               g.progressPath.c_str());
    WritePrivateProfileStringW(L"stats", L"seconds",
                               IntToString(g.totalSeconds).c_str(),
                               g.progressPath.c_str());
    WritePrivateProfileStringW(L"stats", L"lastdate", g.lastDate.c_str(),
                               g.progressPath.c_str());
}

static bool Unlocked(int index) {
    if (index <= 0) return true;
    if (index >= (int)g.lessons.size()) return false;
    return g.passed[index - 1];
}

static int PassedCount() {
    int n = 0;
    for (size_t i = 0; i < g.lessons.size(); ++i) {
        if (g.passed[i]) ++n;
    }
    return n;
}

static int BestWpm() {
    int best = 0;
    for (size_t i = 0; i < g.lessons.size(); ++i) {
        if (g.bestWpm[i] > best) best = g.bestWpm[i];
    }
    return best;
}

static int NextLessonIndex() {
    for (size_t i = 0; i < g.lessons.size(); ++i) {
        if (!g.passed[i] && Unlocked((int)i)) return (int)i;
    }
    return (int)g.lessons.size() - 1;
}

static void UpdateStreakAndTime(DWORD elapsedMs) {
    g.totalSeconds += (int)(elapsedMs / 1000);
    SYSTEMTIME now;
    GetLocalTime(&now);
    WString today = FormatDateYmd(now);
    if (g.lastDate == today) {
        SaveProgress();
        return;
    }
    SYSTEMTIME y = now;
    if (y.wDay > 1) {
        y.wDay -= 1;
    } else if (y.wMonth > 1) {
        y.wMonth -= 1;
        y.wDay = 31;
        while (y.wDay > 28) {
            SYSTEMTIME t = y;
            t.wDay = 1;
            FILETIME ft;
            if (!SystemTimeToFileTime(&t, &ft)) break;
            // 用下个月 1 号减一天求当月天数
            SYSTEMTIME next = t;
            if (next.wMonth == 12) {
                next.wMonth = 1;
                next.wYear += 1;
            } else {
                next.wMonth += 1;
            }
            FILETIME nft;
            SystemTimeToFileTime(&next, &nft);
            ULARGE_INTEGER a, b;
            a.LowPart = ft.dwLowDateTime;
            a.HighPart = ft.dwHighDateTime;
            b.LowPart = nft.dwLowDateTime;
            b.HighPart = nft.dwHighDateTime;
            // 100ns 单位，一天 = 864000000000
            ULONGLONG diff = b.QuadPart - a.QuadPart;
            ULONGLONG days = diff / 864000000000ULL;
            y.wDay = (WORD)days;
            break;
        }
    } else {
        y.wMonth = 12;
        y.wDay = 31;
        if (y.wYear > 1601) y.wYear -= 1;
    }
    if (g.lastDate == FormatDateYmd(y)) ++g.streak;
    else g.streak = 1;
    g.lastDate = today;
    SaveProgress();
}

// ---------------- 热点与切换 ----------------
static void AddHotspot(RECT r, int id, bool enabled = true) {
    if (id == A_NONE) return;
    Hotspot h;
    h.rect = r;
    h.id = id;
    h.enabled = enabled;
    g_hotspots.push_back(h);
}

static int HitTest(int x, int y) {
    for (int i = (int)g_hotspots.size() - 1; i >= 0; --i) {
        const RECT& r = g_hotspots[i].rect;
        if (x >= r.left && x < r.right && y >= r.top && y < r.bottom) {
            return g_hotspots[i].enabled ? g_hotspots[i].id : -1;
        }
    }
    return -1;
}

static void EnsureBackBuffer(int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (g_backDC && g_backW == w && g_backH == h) return;
    HDC screen = GetDC(NULL);
    if (!g_backDC) g_backDC = CreateCompatibleDC(screen);
    HBITMAP newBitmap = CreateCompatibleBitmap(screen, w, h);
    if (newBitmap) {
        HGDIOBJ old = SelectObject(g_backDC, newBitmap);
        (void)old;
        if (g_backBitmap) DeleteObject(g_backBitmap);
        g_backBitmap = newBitmap;
        g_backW = w;
        g_backH = h;
    }
    ReleaseDC(NULL, screen);
}

static void InvalidateAll() {
    InvalidateRect(g.hwnd, NULL, FALSE);
}

// ---------------- 按钮与卡片 ----------------
enum ButtonStyle {
    BTN_PRIMARY = 0,
    BTN_SECONDARY,
    BTN_GHOST,
    BTN_DANGER
};

static void DrawButton(HDC dc, RECT r, int id, const WString& text,
                       ButtonStyle style, bool enabled, int px = 15) {
    bool hover = (id != A_NONE && g.hover == id && enabled);
    COLORREF fill = C_SURFACE;
    COLORREF border = C_LINE;
    COLORREF ink = C_INK;

    if (style == BTN_PRIMARY) {
        fill = hover ? RGB(13, 104, 97) : C_ACCENT;
        border = fill;
        ink = RGB(250, 247, 238);
    } else if (style == BTN_SECONDARY) {
        fill = hover ? C_SURFACE2 : C_SURFACE;
        border = hover ? C_ACCENT : C_LINE;
        ink = C_INK;
    } else if (style == BTN_GHOST) {
        fill = hover ? C_SURFACE2 : C_BG;
        border = hover ? C_LINE : C_BG;
        ink = C_ACCENT_DARK;
    } else if (style == BTN_DANGER) {
        fill = hover ? C_RED_SOFT : C_SURFACE;
        border = C_RED;
        ink = C_RED;
    }
    if (!enabled) {
        fill = C_SURFACE2;
        border = C_LINE;
        ink = RGB(168, 159, 146);
    }

    RoundFill(dc, r, S(10), fill, border);
    DrawTextRect(dc, text, r, GetFont(S(px), true, false), ink,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (id != A_NONE) AddHotspot(r, id, enabled);
}

static void DrawBadge(HDC dc, RECT r, const WString& text, COLORREF bg,
                      COLORREF fg, int px = 12) {
    RoundFill(dc, r, r.bottom - r.top, bg, bg);
    DrawTextRect(dc, text, r, GetFont(S(px), true, false), fg,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void DrawPill(HDC dc, RECT r, const WString& text, bool active,
                     int id, bool enabled = true) {
    bool hover = (g.hover == id && enabled);
    COLORREF fill = active ? C_ACCENT : (hover ? C_SURFACE2 : C_SURFACE);
    COLORREF border = active ? C_ACCENT : C_LINE;
    COLORREF ink = active ? RGB(250, 247, 238) : C_INK;
    if (!enabled) {
        fill = C_SURFACE2;
        border = C_LINE;
        ink = RGB(168, 159, 146);
    }
    RoundFill(dc, r, S(9), fill, border);
    DrawTextRect(dc, text, r, GetFont(S(13), active, false), ink,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (id != A_NONE) AddHotspot(r, id, enabled);
}

// ---------------- 顶部栏 ----------------
static void DrawHeader(HDC dc, bool subpage) {
    Fill(dc, R(0, 0, g.width, S(70)), C_BG);
    DrawLine(dc, 0, S(70) - 1, g.width, S(70) - 1, C_LINE);

    if (subpage) {
        RECT back = R(S(44), S(17), S(74), S(32));
        DrawButton(dc, back, A_BACK, T(L"app", L"back"), BTN_SECONDARY, true, 13);
        RECT nameRect = R(S(136), S(18), S(300), S(30));
        DrawTextRect(dc, T(L"app", L"name"), nameRect, GetFont(S(14), true, false),
                     C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    } else {
        RECT logo = R(S(44), S(17), S(36), S(36));
        RoundFill(dc, logo, S(9), C_ACCENT, C_ACCENT);
        DrawTextRect(dc, T(L"app", L"logo"), logo, GetFont(S(21), true, true), C_SURFACE,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        AddHotspot(logo, A_BRAND);

        RECT nameRect = R(S(92), S(16), S(260), S(24));
        DrawTextRect(dc, T(L"app", L"name"), nameRect, GetFont(S(18), true, false),
                     C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        RECT tagRect = R(S(92), S(40), S(260), S(18));
        DrawTextRect(dc, T(L"app", L"tagline"), tagRect, GetFont(S(11), false, false),
                     C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    struct Nav { int id; const wchar_t* key; View view; };
    Nav navs[] = {
        {A_NAV_COURSE, L"nav_course", VIEW_COURSE},
        {A_NAV_ARTICLE, L"nav_article", VIEW_ARTICLE},
        {A_NAV_GAME, L"nav_game", VIEW_GAME_MENU},
        {A_NAV_RACE, L"nav_race", VIEW_RACE_MENU},
        {A_NAV_SETTINGS, L"nav_settings", VIEW_SETTINGS},
        {A_NAV_HELP, L"nav_help", VIEW_HELP}
    };
    int x = g.width - S(44);
    HFONT navFont = GetFont(S(13), false, false);
    for (int i = 5; i >= 0; --i) {
        WString label = T(L"app", navs[i].key);
        int w = TextWidth(dc, label, navFont) + S(22);
        RECT r = R(x - w, S(22), w, S(28));
        bool active = (g.view == navs[i].view);
        if (navs[i].id == A_NAV_RACE &&
            (g.view == VIEW_RACE_LOBBY || g.view == VIEW_RACE_PLAY ||
             g.view == VIEW_RACE_RESULT)) {
            active = true;
        }
        DrawTextRect(dc, label, r, navFont, active ? C_ACCENT_DARK : C_SOFT,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        AddHotspot(r, navs[i].id);
        x -= w + S(4);
    }
}

static void DrawBackButton(HDC dc, int id) {
    RECT r = R(S(44), S(17), S(74), S(32));
    DrawButton(dc, r, id, T(L"app", L"back"), BTN_SECONDARY, true, 13);
}

static void DrawFooter(HDC dc, bool showVersion) {
    WString note = T(L"app", L"data_note");
    if (showVersion) {
        std::vector<WString> a;
        a.push_back(KEYZEN_VERSION);
        note += L"    " + TF(L"app", L"version", a);
    }
    RECT r = R(S(40), g.height - S(30), g.width - S(80), S(20));
    DrawTextRect(dc, note, r, GetFont(S(11), false, false), RGB(150, 141, 128),
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// ---------------- 首页 ----------------
static void DrawHomeRowCard(HDC dc, RECT card) {
    RoundFill(dc, card, S(18), C_SURFACE, C_LINE);
    RECT title = R(card.left + S(20), card.top + S(16), card.right - card.left - S(40), S(24));
    DrawTextRect(dc, T(L"home", L"home_row"), title, GetFont(S(16), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT sub = R(card.left + S(20), card.top + S(40), card.right - card.left - S(40), S(18));
    DrawTextRect(dc, T(L"home", L"home_row_sub"), sub, GetFont(S(11), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    WString keys = L"ASDFJKL;";
    int keyW = S(31);
    int gap = S(6);
    int total = 8 * keyW + 7 * gap + S(12);
    int x = card.left + (card.right - card.left - total) / 2;
    int y = card.top + S(70);
    for (int i = 0; i < 8; ++i) {
        wchar_t ch = keys[i];
        if (i == 4) x += S(12);
        RECT k = R(x, y, keyW, S(38));
        COLORREF fc = FingerColor(ch);
        COLORREF fill = RGB((GetRValue(fc) + 255 * 3) / 4,
                            (GetGValue(fc) + 255 * 3) / 4,
                            (GetBValue(fc) + 255 * 3) / 4);
        RoundFill(dc, k, S(7), fill, fc);
        DrawTextRect(dc, WString(1, ch), k, GetFont(S(14), true, true), fc,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (ch == L'F' || ch == L'J') {
            RECT bump = R(k.left + keyW / 2 - S(5), k.bottom - S(6), S(10), S(2));
            Fill(dc, bump, fc);
        }
        x += keyW + gap;
    }

    RECT note = R(card.left + S(20), card.top + S(124),
                  card.right - card.left - S(40), card.bottom - card.top - S(136));
    DrawTextRect(dc, T(L"home", L"home_row_note"), note,
                 GetFont(S(12), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);
}

static void DrawModuleCard(HDC dc, RECT card, int id,
                           const WString& title, const WString& desc,
                           const WString& action, const WString& extra) {
    bool hover = (g.hover == id);
    RoundFill(dc, card, S(16), hover ? C_SURFACE : C_SURFACE,
              hover ? C_ACCENT : C_LINE);
    RECT t = R(card.left + S(22), card.top + S(20),
               card.right - card.left - S(44), S(28));
    DrawTextRect(dc, title, t, GetFont(S(20), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT d = R(card.left + S(22), card.top + S(54),
               card.right - card.left - S(44), S(58));
    DrawTextRect(dc, desc, d, GetFont(S(12), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);
    if (!extra.empty()) {
        RECT e = R(card.left + S(22), card.top + S(112),
                   card.right - card.left - S(44), S(20));
        DrawTextRect(dc, extra, e, GetFont(S(11), false, false), C_MUTED,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    RECT a = R(card.left + S(22), card.bottom - S(38),
               card.right - card.left - S(44), S(22));
    DrawTextRect(dc, action, a, GetFont(S(13), true, false), C_ACCENT_DARK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    AddHotspot(card, id);
}

static void DrawHomePreview(HDC dc, RECT r, int action) {
    RoundFill(dc, r, S(12), C_SURFACE2, C_LINE);

    if (action == A_NAV_COURSE) {
        const wchar_t* keys = L"ASDFJKL;";
        int keyW = S(18);
        int gap = S(3);
        int total = 8 * keyW + 7 * gap + S(10);
        int x = r.left + (r.right - r.left - total) / 2;
        int y = r.top + S(34);
        for (int i = 0; i < 8; ++i) {
            wchar_t ch = keys[i];
            if (i == 4) x += S(8);
            RECT k = R(x, y, keyW, S(26));
            COLORREF fc = FingerColor(ch);
            COLORREF fill = RGB((GetRValue(fc) + 255 * 4) / 5,
                                (GetGValue(fc) + 255 * 4) / 5,
                                (GetBValue(fc) + 255 * 4) / 5);
            RoundFill(dc, k, S(5), fill, fc);
            DrawTextRect(dc, WString(1, ch), k, GetFont(S(9), true, true), fc,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            x += keyW + gap;
        }
        RECT track = R(r.left + S(18), r.bottom - S(42), r.right - r.left - S(36), S(6));
        RoundFill(dc, track, S(3), C_LINE, C_LINE);
        RECT fill = R(track.left, track.top,
                      (int)((track.right - track.left) * 0.35), S(6));
        RoundFill(dc, fill, S(3), C_ACCENT, C_ACCENT);
        return;
    }

    if (action == A_NAV_ARTICLE) {
        for (int i = 0; i < 4; ++i) {
            int w = (int)((r.right - r.left - S(36)) * (i == 3 ? 0.62 : 0.9));
            RECT line = R(r.left + S(18), r.top + S(28) + i * S(18), w, S(5));
            RoundFill(dc, line, S(2), i == 3 ? C_LINE : RGB(210, 202, 188),
                      i == 3 ? C_LINE : RGB(210, 202, 188));
        }
        WString tags[2];
        tags[0] = T(L"home", L"preview_txt");
        tags[1] = T(L"home", L"preview_pinyin");
        int x = r.left + S(18);
        for (int i = 0; i < 2; ++i) {
            int w = TextWidth(dc, tags[i], GetFont(S(9), false, false)) + S(16);
            RECT t = R(x, r.bottom - S(46), w, S(22));
            RoundFill(dc, t, S(6), i == 0 ? C_ACCENT_SOFT : C_SURFACE,
                      i == 0 ? C_ACCENT_SOFT : C_LINE);
            DrawTextRect(dc, tags[i], t, GetFont(S(9), false, false),
                         i == 0 ? C_ACCENT_DARK : C_MUTED,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            x += w + S(8);
        }
        return;
    }

    if (action == A_NAV_GAME) {
        RoundFill(dc, r, S(12), C_GAME_BG, C_GAME_LINE);
        for (int i = 0; i < 3; ++i) {
            int w = (int)((r.right - r.left) * (0.42 + i * 0.06));
            int x = r.left + (r.right - r.left - w) / 2 + (i % 2 ? S(6) : -S(6));
            RECT chip = R(x, r.top + S(26) + i * S(36), w, S(24));
            RoundFill(dc, chip, S(5), C_GAME_LINE, C_GAME_DIM);
            RECT bar = R(chip.left + S(8), chip.top + S(9), w - S(16), S(4));
            Fill(dc, bar, i == 0 ? C_GAME_TEXT : C_GAME_DIM);
        }
        RECT floor = R(r.left + S(18), r.bottom - S(22), r.right - r.left - S(36), S(3));
        Fill(dc, floor, C_GAME_DIM);
        return;
    }

    if (action == A_NAV_RACE) {
        for (int i = 0; i < 3; ++i) {
            int y = r.top + S(34) + i * S(42);
            RECT dot = R(r.left + S(18), y + S(3), S(12), S(12));
            RoundFill(dc, dot, S(6), i == 0 ? C_ACCENT : C_LINE,
                      i == 0 ? C_ACCENT : C_LINE);
            RECT name = R(r.left + S(38), y, S(42), S(8));
            RoundFill(dc, name, S(4), i == 0 ? C_INK : C_LINE,
                      i == 0 ? C_INK : C_LINE);
            RECT track = R(r.left + S(18), y + S(22), r.right - r.left - S(36), S(6));
            RoundFill(dc, track, S(3), C_LINE, C_LINE);
            RECT fill = R(track.left, track.top,
                          (int)((track.right - track.left) * (0.78 - i * 0.18)), S(6));
            RoundFill(dc, fill, S(3), i == 0 ? C_ACCENT : C_MUTED,
                      i == 0 ? C_ACCENT : C_MUTED);
        }
        return;
    }

    if (action == A_NAV_SETTINGS) {
        for (int i = 0; i < 2; ++i) {
            int y = r.top + S(54) + i * S(58);
            RECT label = R(r.left + S(18), y, r.right - r.left - S(88), S(8));
            RoundFill(dc, label, S(4), C_LINE, C_LINE);
            RECT track = R(r.right - S(62), y - S(6), S(40), S(20));
            RoundFill(dc, track, S(10), C_ACCENT, C_ACCENT);
            RECT knob = R(track.right - S(18), track.top + S(2), S(16), S(16));
            RoundFill(dc, knob, S(8), C_SURFACE, C_SURFACE);
        }
        return;
    }

    for (int i = 0; i < 3; ++i) {
        int y = r.top + S(36) + i * S(42);
        RECT circle = R(r.left + S(18), y, S(20), S(20));
        RoundFill(dc, circle, S(10), C_ACCENT_SOFT, C_ACCENT_SOFT);
        DrawTextRect(dc, IntToString(i + 1), circle, GetFont(S(9), true, true),
                     C_ACCENT_DARK, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        RECT line = R(r.left + S(48), y + S(6), r.right - r.left - S(66), S(7));
        RoundFill(dc, line, S(3), C_LINE, C_LINE);
    }
}

static void DrawHome(HDC dc) {
    DrawHeader(dc, false);

    int margin = S(44);
    int top = S(92);
    int leftW = S(326);
    int listY = top + S(56);
    int rowH = S(52);
    int rowGap = S(7);
    int rightX = margin + leftW + S(20);
    int rightW = g.width - rightX - margin;
    int detailH = S(400);

    RECT selectTitle = R(margin, top, leftW, S(32));
    DrawTextRect(dc, T(L"home", L"select"), selectTitle, GetFont(S(24), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT selectHint = R(margin, top + S(32), leftW, S(18));
    DrawTextRect(dc, T(L"home", L"hover_hint"), selectHint, GetFont(S(11), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int ids[6] = { A_NAV_COURSE, A_NAV_ARTICLE, A_NAV_GAME,
                         A_NAV_RACE, A_NAV_SETTINGS, A_NAV_HELP };
    const wchar_t* titleKeys[6] = { L"course_title", L"article_title", L"game_title",
                                    L"race_title", L"settings_title", L"help_title" };
    const wchar_t* subKeys[6] = { L"menu_course_sub", L"menu_article_sub", L"menu_game_sub",
                                  L"menu_race_sub", L"menu_settings_sub", L"menu_help_sub" };
    int focusIndex = 0;
    for (int i = 0; i < 6; ++i) {
        if (g.homeFocus == ids[i]) focusIndex = i;
    }

    for (int i = 0; i < 6; ++i) {
        RECT row = R(margin, listY + i * (rowH + rowGap), leftW, rowH);
        bool focus = (focusIndex == i);
        bool hover = (g.hover == ids[i]);
        RoundFill(dc, row, S(12), focus ? C_SURFACE : C_SURFACE2,
                  focus ? C_ACCENT : C_LINE);
        if (focus) {
            RECT strip = R(row.left, row.top + S(10), S(4), rowH - S(20));
            RoundFill(dc, strip, S(2), C_ACCENT, C_ACCENT);
        }
        RECT num = R(row.left + S(16), row.top + S(12), S(28), S(28));
        RoundFill(dc, num, S(8), focus ? C_ACCENT_SOFT : C_BG,
                  focus ? C_ACCENT_SOFT : C_LINE);
        DrawTextRect(dc, IntToString(i + 1), num, GetFont(S(10), true, true),
                     focus ? C_ACCENT_DARK : C_MUTED,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        RECT t = R(row.left + S(54), row.top + S(9), leftW - S(66), S(22));
        DrawTextRect(dc, T(L"home", titleKeys[i]), t, GetFont(S(14), true, false),
                     focus ? C_ACCENT_DARK : C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        RECT s = R(row.left + S(54), row.top + S(29), leftW - S(66), S(16));
        DrawTextRect(dc, T(L"home", subKeys[i]), s, GetFont(S(10), false, false),
                     C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        AddHotspot(row, ids[i]);
    }

    RECT detail = R(rightX, top + S(8), rightW, detailH);
    RoundFill(dc, detail, S(16), C_SURFACE, C_LINE);
    RECT band = R(detail.left, detail.top, detail.right - detail.left, S(5));
    RoundFill(dc, band, S(2), C_ACCENT, C_ACCENT);

    int previewW = S(190);
    int textX = detail.left + S(26);
    int textW = detail.right - detail.left - previewW - S(58);
    RECT eyebrow = R(textX, detail.top + S(24), textW, S(16));
    DrawTextRect(dc, T(L"home", L"feature"), eyebrow, GetFont(S(9), true, false),
                 C_ACCENT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const wchar_t* detailKeys[6] = { L"course_detail", L"article_detail", L"game_detail",
                                     L"race_detail", L"settings_detail", L"help_detail" };
    const wchar_t* actionKeys[6] = { L"enter_course", L"open_article", L"start_game",
                                     L"enter_race", L"open_settings", L"view_help" };
    const wchar_t* featureKeys[6][3] = {
        { L"course_f1", L"course_f2", L"course_f3" },
        { L"article_f1", L"article_f2", L"article_f3" },
        { L"game_f1", L"game_f2", L"game_f3" },
        { L"race_f1", L"race_f2", L"race_f3" },
        { L"settings_f1", L"settings_f2", L"settings_f3" },
        { L"help_f1", L"help_f2", L"help_f3" }
    };

    RECT title = R(textX, detail.top + S(46), textW, S(34));
    DrawTextRect(dc, T(L"home", titleKeys[focusIndex]), title, GetFont(S(24), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    RECT desc = R(textX, detail.top + S(90), textW, S(66));
    DrawTextRect(dc, T(L"home", detailKeys[focusIndex]), desc,
                 GetFont(S(11), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);

    for (int i = 0; i < 3; ++i) {
        int y = detail.top + S(170) + i * S(26);
        RECT dot = R(textX, y + S(5), S(7), S(7));
        RoundFill(dc, dot, S(3), C_ACCENT, C_ACCENT);
        RECT fr = R(textX + S(16), y, textW - S(16), S(18));
        DrawTextRect(dc, T(L"home", featureKeys[focusIndex][i]), fr,
                     GetFont(S(10), false, false), C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    RECT action = R(textX, detail.bottom - S(58), S(156), S(38));
    DrawButton(dc, action, ids[focusIndex], T(L"home", actionKeys[focusIndex]),
               BTN_PRIMARY, true, 13);

    RECT preview = R(detail.right - previewW - S(22), detail.top + S(28),
                     previewW, S(196));
    DrawHomePreview(dc, preview, ids[focusIndex]);

    // 统计条
    int statsY = top + detailH + S(18);
    int heroW = g.width - margin * 2;
    RECT stats = R(margin, statsY, heroW, S(58));
    RoundFill(dc, stats, S(14), C_SURFACE, C_LINE);
    struct StatItem { WString label; WString value; };
    StatItem items[4];
    items[0].label = T(L"home", L"stat_passed");
    items[0].value = TF(L"home", L"progress_value",
                            Args2(IntToString(PassedCount()),
                                  IntToString((int)g.lessons.size())));
    items[1].label = T(L"home", L"stat_best");
    items[1].value = BestWpm() > 0
        ? TF(L"home", L"wpm_value", std::vector<WString>(1, IntToString(BestWpm())))
        : T(L"stats", L"none");
    items[2].label = T(L"home", L"stat_time");
    items[2].value = FormatDuration(g.totalSeconds);
    items[3].label = T(L"home", L"stat_streak");
    items[3].value = g.streak > 0 ? IntToString(g.streak) + L" " + T(L"home", L"day_unit")
                                  : T(L"stats", L"none");
    int colW = heroW / 4;
    for (int i = 0; i < 4; ++i) {
        RECT cell = R(stats.left + colW * i, stats.top, colW, stats.bottom - stats.top);
        if (i > 0) DrawLine(dc, cell.left, cell.top + S(12), cell.left,
                            cell.bottom - S(12), C_LINE);
        RECT lb = R(cell.left + S(20), cell.top + S(8), colW - S(28), S(16));
        DrawTextRect(dc, items[i].label, lb, GetFont(S(10), false, false),
                     C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        RECT vb = R(cell.left + S(20), cell.top + S(27), colW - S(28), S(22));
        DrawTextRect(dc, items[i].value, vb, GetFont(S(16), true, false),
                     C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    DrawFooter(dc, true);
}

// ---------------- 课程列表 ----------------
static void DrawCourse(HDC dc) {
    DrawHeader(dc, true);

    RECT title = R(S(48), S(86), S(500), S(40));
    DrawTextRect(dc, T(L"course", L"title"), title, GetFont(S(30), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT sub = R(S(48), S(128), S(560), S(22));
    DrawTextRect(dc, T(L"course", L"subtitle"), sub, GetFont(S(13), false, false),
                 C_SOFT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    WString prog = TF(L"course", L"progress",
                      Args2(IntToString(PassedCount()),
                            IntToString((int)g.lessons.size())));
    RECT pr = R(g.width - S(48) - S(190), S(96), S(190), S(30));
    DrawBadge(dc, pr, prog, C_ACCENT_SOFT, C_ACCENT_DARK, 12);

    int margin = S(48);
    int gap = S(12);
    int cardW = (g.width - margin * 2 - gap * 3) / 4;
    int cardH = S(68);
    int startY = S(166);
    int rowGap = S(8);

    for (size_t i = 0; i < g.lessons.size(); ++i) {
        int col = (int)i % 4;
        int row = (int)i / 4;
        RECT card = R(margin + col * (cardW + gap), startY + row * (cardH + rowGap),
                      cardW, cardH);
        bool unlocked = Unlocked((int)i);
        bool done = g.passed[i];
        bool hover = (g.hover == A_LESSON_BASE + (int)i && unlocked);
        RoundFill(dc, card, S(12), hover ? C_SURFACE2 : C_SURFACE,
                  hover ? C_ACCENT : C_LINE);
        if (!unlocked) {
            RoundOutline(dc, card, S(12), C_LINE, PS_DOT);
            RoundFill(dc, card, S(12), C_BG, C_BG);
            RoundOutline(dc, card, S(12), C_LINE, PS_DOT);
        }
        if (done) {
            RECT strip = R(card.left, card.top + S(10), S(4), cardH - S(20));
            Fill(dc, strip, C_ACCENT);
        }

        RECT num = R(card.left + S(14), card.top + S(20), S(34), S(34));
        RoundFill(dc, num, S(8), done ? C_ACCENT : C_SURFACE2,
                  done ? C_ACCENT : C_LINE);
        DrawTextRect(dc, IntToString((int)i + 1), num,
                     GetFont(S(12), true, true),
                     done ? C_SURFACE : C_MUTED,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        RECT t = R(card.left + S(58), card.top + S(13),
                   cardW - S(70), S(22));
        DrawTextRect(dc, g.lessons[i].title, t, GetFont(S(14), true, false),
                     unlocked ? C_INK : RGB(160, 151, 138),
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        WString status;
        COLORREF sc = C_MUTED;
        if (done) {
            std::vector<WString> a;
            a.push_back(IntToString(g.bestWpm[i]));
            status = TF(L"course", L"passed", a);
            sc = C_ACCENT_DARK;
        } else if (unlocked) {
            status = T(L"course", L"todo");
            sc = C_ACCENT;
        } else {
            status = T(L"course", L"locked");
        }
        RECT s = R(card.left + S(58), card.top + S(39),
                   cardW - S(70), S(20));
        DrawTextRect(dc, status, s, GetFont(S(11), false, false), sc,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        if (unlocked) AddHotspot(card, A_LESSON_BASE + (int)i, true);
    }

    DrawFooter(dc, false);
}

// ---------------- 打字页 ----------------
#define TIMER_CLOCK 1
#define TIMER_GAME  2
#define TIMER_RACE  3

struct TextLine {
    size_t start;
    size_t end;
};

static void TypingPage(WString& pageText, size_t& pageStart, size_t& pageEnd) {
    if (g.typingMode == 0) {
        pageText = g.typing.Target();
        pageStart = 0;
        pageEnd = pageText.size();
        return;
    }
    if (g.articlePages.empty()) {
        pageText.clear();
        pageStart = pageEnd = 0;
        return;
    }
    if (g.articlePage < 0) g.articlePage = 0;
    if (g.articlePage >= (int)g.articlePages.size()) {
        g.articlePage = (int)g.articlePages.size() - 1;
    }
    pageStart = 0;
    for (int i = 0; i < g.articlePage; ++i) {
        pageStart += g.articlePages[i].size() + 1;
    }
    pageText = g.articlePages[g.articlePage];
    if (g.articlePage + 1 < (int)g.articlePages.size()) pageText += L" ";
    pageEnd = pageStart + pageText.size();
}

static void WrapPage(const WString& text, int cols, std::vector<TextLine>& lines) {
    lines.clear();
    if (text.empty()) return;
    if (cols < 8) cols = 8;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = start + (size_t)cols;
        if (end > text.size()) end = text.size();
        if (end < text.size()) {
            size_t space = text.rfind(L' ', end - 1);
            if (space != WString::npos && space > start + (size_t)cols / 2) {
                end = space + 1;
            }
        }
        TextLine line;
        line.start = start;
        line.end = end;
        lines.push_back(line);
        start = end;
    }
}

static void DrawTypingStats(HDC dc, int top) {
    int margin = S(48);
    int w = g.width - margin * 2;
    int cellW = w / 4;
    struct Item { WString label; WString value; };
    Item items[4];
    items[0].label = T(L"typing", L"wpm");
    items[0].value = IntToString(g.typing.Wpm());
    items[1].label = T(L"typing", L"accuracy");
    items[1].value = IntToString(g.typing.Accuracy()) + L"%";
    items[2].label = T(L"typing", L"time");
    items[2].value = FormatClock(g.typing.ElapsedMs());
    items[3].label = T(L"typing", L"errors");
    items[3].value = IntToString(g.typing.Errors());

    for (int i = 0; i < 4; ++i) {
        RECT cell = R(margin + cellW * i, top, cellW, S(54));
        if (i > 0) DrawLine(dc, cell.left, cell.top + S(10), cell.left,
                            cell.bottom - S(10), C_LINE);
        RECT lb = R(cell.left + S(18), cell.top + S(6), cellW - S(24), S(16));
        DrawTextRect(dc, items[i].label, lb, GetFont(S(10), false, false),
                     C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        RECT vb = R(cell.left + S(18), cell.top + S(24), cellW - S(24), S(24));
        DrawTextRect(dc, items[i].value, vb, GetFont(S(20), true, true),
                     C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
}

static void DrawKeyboard(HDC dc, int top, wchar_t expected) {
    const wchar_t* rows[3] = { L"qwertyuiop", L"asdfghjkl;'", L"zxcvbnm,./" };
    int keyW = S(42);
    int keyH = S(34);
    int gap = S(5);
    int offsets[3] = { 0, S(12), S(24) };
    HFONT keyFont = GetFont(S(13), false, true);
    wchar_t lower = expected;
    ShiftBase(expected, lower);

    for (int r = 0; r < 3; ++r) {
        int len = (int)wcslen(rows[r]);
        int rowW = len * keyW + (len - 1) * gap;
        int x = (g.width - rowW) / 2 + offsets[r];
        int y = top + r * (keyH + gap);
        for (int c = 0; c < len; ++c) {
            wchar_t ch = rows[r][c];
            RECT k = R(x, y, keyW, keyH);
            COLORREF fc = FingerColor(ch);
            bool isNext = (ch == lower);
            COLORREF fill;
            COLORREF ink;
            if (isNext) {
                if (GetTickCount() < g.flashUntil) {
                    fill = C_RED;
                    ink = C_SURFACE;
                } else {
                    fill = fc;
                    ink = C_SURFACE;
                }
            } else {
                fill = RGB((GetRValue(fc) + 255 * 6) / 7,
                           (GetGValue(fc) + 255 * 6) / 7,
                           (GetBValue(fc) + 255 * 6) / 7);
                ink = fc;
            }
            RoundFill(dc, k, S(6), fill, fc);
            WString label(1, ch);
            if (ch >= L'a' && ch <= L'z') label[0] = (wchar_t)(ch - L'a' + L'A');
            DrawTextRect(dc, label, k, keyFont, ink,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            x += keyW + gap;
        }
    }

    int sy = top + 3 * (keyH + gap) + S(4);
    int sw = S(250);
    RECT space = R((g.width - sw) / 2, sy, sw, S(28));
    bool nextSpace = (expected == L' ');
    COLORREF fill = nextSpace ? C_ACCENT : C_SURFACE2;
    RoundFill(dc, space, S(6), fill, nextSpace ? C_ACCENT : C_LINE);
    DrawTextRect(dc, T(L"typing", L"space"), space, GetFont(S(11), false, false),
                 nextSpace ? C_SURFACE : C_MUTED,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void DrawNextHint(HDC dc, int top) {
    WString expected = g.typing.Expected();
    if (expected.empty()) return;
    wchar_t ch = expected[0];
    wchar_t base = ch;
    bool shift = ShiftBase(ch, base);
    WString keyText = DisplayChar(ch);
    WString label;
    std::vector<WString> args;
    args.push_back(keyText);
    args.push_back(FingerName(base));
    if (shift) label = TF(L"typing", L"next_shift", args);
    else label = TF(L"typing", L"next", args);

    HFONT font = GetFont(S(13), false, false);
    int tw = TextWidth(dc, label, font);
    int total = tw + S(40);
    int x = (g.width - total) / 2;
    int y = top;

    HBRUSH dot = CreateSolidBrush(FingerColor(base));
    HGDIOBJ old = SelectObject(dc, dot);
    Ellipse(dc, x, y + S(7), x + S(11), y + S(18));
    SelectObject(dc, old);
    DeleteObject(dot);

    RECT kr = R(x + S(18), y + S(2), S(30), S(24));
    RoundFill(dc, kr, S(5), C_SURFACE, FingerColor(base));
    DrawTextRect(dc, keyText, kr, GetFont(S(11), true, true), C_INK,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT tr = R(x + S(54), y, tw + S(4), S(28));
    DrawTextRect(dc, label, tr, font, C_SOFT,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

static void DrawTyping(HDC dc) {
    Fill(dc, R(0, 0, g.width, g.height), C_BG);

    // 顶栏
    Fill(dc, R(0, 0, g.width, S(66)), C_BG);
    DrawLine(dc, 0, S(66) - 1, g.width, S(66) - 1, C_LINE);
    DrawBackButton(dc, A_TYPING_BACK);
    RECT kicker = R(S(132), S(10), S(620), S(18));
    DrawTextRect(dc, g.typingKicker, kicker, GetFont(S(10), true, false),
                 C_ACCENT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT title = R(S(132), S(26), S(620), S(26));
    DrawTextRect(dc, g.typingTitle, title, GetFont(S(18), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    if (g.typingMode == 1 && !g.articlePages.empty()) {
        std::vector<WString> a;
        a.push_back(IntToString(g.articlePage + 1));
        a.push_back(IntToString((int)g.articlePages.size()));
        WString page = TF(L"typing", L"article_page", a);
        RECT pr = R(g.width - S(300), S(20), S(252), S(24));
        DrawTextRect(dc, page, pr, GetFont(S(11), false, false), C_MUTED,
                     DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    DrawTypingStats(dc, S(78));

    WString pageText;
    size_t pageStart = 0, pageEnd = 0;
    TypingPage(pageText, pageStart, pageEnd);

    // 进度条
    int margin = S(48);
    int barY = S(144);
    int barW = g.width - margin * 2 - S(116);
    RECT track = R(margin, barY, barW, S(6));
    RoundFill(dc, track, S(3), C_SURFACE2, C_SURFACE2);
    double frac = g.typing.Target().empty() ? 0.0
                  : (double)g.typing.Index() / (double)g.typing.Target().size();
    if (frac > 1.0) frac = 1.0;
    if (frac > 0.001) {
        RECT fillr = R(margin, barY, (int)(barW * frac), S(6));
        RoundFill(dc, fillr, S(3), C_ACCENT, C_ACCENT);
    }
    WString prog;
    if (g.typingMode == 1) {
        std::vector<WString> a;
        a.push_back(IntToString((int)g.typing.Index()));
        a.push_back(IntToString((int)g.typing.Target().size()));
        prog = TF(L"typing", L"article_progress", a);
    } else {
        std::vector<WString> a;
        a.push_back(IntToString((int)g.typing.Index()));
        a.push_back(IntToString((int)g.typing.Target().size()));
        prog = TF(L"typing", L"progress", a);
    }
    RECT pr = R(g.width - margin - S(108), barY - S(8), S(108), S(22));
    DrawTextRect(dc, prog, pr, GetFont(S(10), false, true), C_MUTED,
                 DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    // 文本面板
    int panelTop = S(164);
    int panelH = g.showKeyboard ? S(214) : S(350);
    RECT panel = R(margin, panelTop, g.width - margin * 2, panelH);
    RoundFill(dc, panel, S(14), C_SURFACE, C_LINE);

    HFONT mono = GetFont(S(24), false, true);
    UseFont(dc, mono);
    SIZE msz;
    GetTextExtentPoint32W(dc, L"M", 1, &msz);
    int charW = msz.cx;
    if (charW < 1) charW = S(14);
    int lineH = S(36);
    int padX = S(24);
    int padY = S(16);
    int cols = (panel.right - panel.left - padX * 2) / charW;
    int maxLines = (panelH - padY * 2) / lineH;
    if (maxLines < 1) maxLines = 1;

    std::vector<TextLine> lines;
    WrapPage(pageText, cols, lines);
    size_t rel = 0;
    bool hasCurrent = false;
    if (g.typing.Index() >= pageStart && g.typing.Index() < pageEnd) {
        rel = g.typing.Index() - pageStart;
        hasCurrent = true;
    }
    bool flashing = GetTickCount() < g.flashUntil;

    int visibleLines = (int)lines.size();
    if (visibleLines > maxLines) visibleLines = maxLines;
    int blockH = visibleLines * lineH;
    int textTop = panel.top + (panelH - blockH) / 2;
    if (textTop < panel.top + padY) textTop = panel.top + padY;

    SetBkMode(dc, TRANSPARENT);
    for (size_t li = 0; li < lines.size() && (int)li < maxLines; ++li) {
        int y = textTop + (int)li * lineH;
        for (size_t k = lines[li].start; k < lines[li].end; ++k) {
            int col = (int)(k - lines[li].start);
            int x = panel.left + padX + col * charW;
            wchar_t ch = pageText[k];
            bool current = hasCurrent && (k == rel);
            COLORREF fg = (k < rel) ? RGB(154, 146, 133) : C_INK;
            if (current) {
                RECT bg = R(x - S(2), y + S(4), charW + S(4), lineH - S(8));
                RoundFill(dc, bg, S(5), flashing ? C_RED_SOFT : C_ACCENT_SOFT,
                          flashing ? C_RED_SOFT : C_ACCENT_SOFT);
                fg = flashing ? C_RED : C_ACCENT_DARK;
            }
            if (ch != L' ') {
                SetTextColor(dc, fg);
                TextOutW(dc, x, y, &ch, 1);
            } else if (current) {
                RECT bar = R(x, y + lineH - S(11), charW - S(2), S(3));
                Fill(dc, bar, flashing ? C_RED : C_ACCENT);
            }
        }
    }

    if (g.typing.Paused()) {
        RECT pause = R(panel.left + S(16), panel.bottom - S(36),
                       panel.right - panel.left - S(32), S(24));
        RoundFill(dc, pause, S(8), C_SURFACE2, C_LINE);
        DrawTextRect(dc, T(L"typing", L"paused"), pause,
                     GetFont(S(11), false, false), C_GOLD,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    if (g.showHints) DrawNextHint(dc, g.showKeyboard ? S(390) : S(528));
    if (g.showKeyboard) DrawKeyboard(dc, S(426), g.typing.Expected().empty()
                                     ? 0 : g.typing.Expected()[0]);

    // 底部提示或状态
    WString foot = T(L"typing", L"hint") + L"    " + T(L"typing", L"esc");
    COLORREF footColor = C_MUTED;
    if (!g.statusText.empty() && GetTickCount() < g.statusUntil) {
        foot = g.statusText;
        footColor = g.statusError ? C_RED : C_GOLD;
    }
    RECT fr = R(S(40), g.height - S(44), g.width - S(80), S(22));
    DrawTextRect(dc, foot, fr, GetFont(S(11), false, false), footColor,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// ---------------- 结果页 ----------------
static void DrawResult(HDC dc) {
    DrawHeader(dc, true);

    int cardW = S(720);
    if (cardW > g.width - S(80)) cardW = g.width - S(80);
    int cardH = S(470);
    int x = (g.width - cardW) / 2;
    int y = S(96);
    if (y + cardH > g.height - S(30)) cardH = g.height - S(30) - y;
    RECT card = R(x, y, cardW, cardH);
    RoundFill(dc, card, S(20), C_SURFACE, C_LINE);

    WString badge;
    COLORREF badgeBg = C_ACCENT_SOFT;
    COLORREF badgeFg = C_ACCENT_DARK;
    if (g.resMode == 1) {
        badge = T(L"result", L"badge_done");
    } else if (g.resPassed) {
        badge = T(L"result", L"badge_pass");
    } else {
        badge = T(L"result", L"badge_fail");
        badgeBg = C_RED_SOFT;
        badgeFg = C_RED;
    }
    RECT br = R(x + cardW / 2 - S(48), y + S(24), S(96), S(26));
    DrawBadge(dc, br, badge, badgeBg, badgeFg, 11);

    WString title;
    if (g.resMode == 1) title = T(L"result", L"title_article");
    else if (g.resPassed) title = T(L"result", L"title_pass");
    else title = T(L"result", L"title_miss");
    RECT tr = R(x + S(30), y + S(62), cardW - S(60), S(44));
    DrawTextRect(dc, title, tr, GetFont(S(30), true, false), C_INK,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    WString sub;
    if (g.resMode == 1) {
        std::vector<WString> a;
        a.push_back(IntToString((int)g.typing.Target().size()));
        a.push_back(FormatClock(g.resTime));
        sub = TF(L"result", L"article_note", a);
    } else if (g.resPassed) {
        int next = g.currentLesson + 1;
        if (next < (int)g.lessons.size()) {
            std::vector<WString> a;
            a.push_back(g.lessons[next].title);
            sub = TF(L"result", L"pass_note", a);
        } else {
            sub = T(L"result", L"last_note");
        }
    } else {
        std::vector<WString> a;
        a.push_back(IntToString(g.resAccuracy));
        sub = TF(L"result", L"fail_note", a);
    }
    RECT sr = R(x + S(36), y + S(110), cardW - S(72), S(40));
    DrawTextRect(dc, sub, sr, GetFont(S(13), false, false), C_SOFT,
                 DT_CENTER | DT_TOP | DT_WORDBREAK);

    struct Metric { WString label; WString value; WString unit; };
    Metric m[4];
    m[0].label = T(L"result", L"wpm");
    m[0].value = IntToString(g.resWpm);
    m[1].label = T(L"result", L"accuracy");
    m[1].value = IntToString(g.resAccuracy) + L"%";
    m[2].label = T(L"result", L"time");
    m[2].value = FormatClock(g.resTime);
    m[3].label = T(L"result", L"errors");
    m[3].value = IntToString(g.resErrors);

    int metricsY = y + S(158);
    int cellW = (cardW - S(72)) / 4;
    for (int i = 0; i < 4; ++i) {
        RECT cell = R(x + S(36) + cellW * i, metricsY, cellW, S(82));
        if (i > 0) DrawLine(dc, cell.left, cell.top + S(8), cell.left,
                            cell.bottom - S(8), C_LINE);
        RECT lb = R(cell.left + S(16), cell.top + S(8), cellW - S(24), S(18));
        DrawTextRect(dc, m[i].label, lb, GetFont(S(10), false, false), C_MUTED,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        RECT vb = R(cell.left + S(16), cell.top + S(30), cellW - S(24), S(38));
        DrawTextRect(dc, m[i].value, vb, GetFont(S(28), true, true), C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    RECT weakTitle = R(x + S(36), y + S(262), cardW - S(72), S(24));
    DrawTextRect(dc, T(L"result", L"weak"), weakTitle, GetFont(S(12), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int cx = x + S(36);
    int cy = y + S(292);
    if (g.resWeak.empty()) {
        RECT none = R(cx, cy, cardW - S(72), S(30));
        DrawTextRect(dc, T(L"result", L"no_weak"), none, GetFont(S(12), false, false),
                     C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    } else {
        for (size_t i = 0; i < g.resWeak.size() && i < 6; ++i) {
            wchar_t ch = g.resWeak[i].first;
            WString label = DisplayChar(ch);
            std::vector<WString> a;
            a.push_back(label);
            a.push_back(IntToString(g.resWeak[i].second));
            WString txt = TF(L"result", L"weak_item", a);
            int w = TextWidth(dc, txt, GetFont(S(11), false, false)) + S(26);
            RECT chip = R(cx, cy, w, S(30));
            RoundFill(dc, chip, S(8), C_SURFACE2, C_LINE);
            DrawTextRect(dc, txt, chip, GetFont(S(11), false, false), C_SOFT,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            cx += w + S(8);
            if (cx > x + cardW - S(100)) {
                cx = x + S(36);
                cy += S(38);
            }
        }
    }

    int by = y + cardH - S(66);
    int bw = S(156);
    int buttonCount = 1; // 再练一次
    if (g.resMode == 0 && g.resPassed && g.currentLesson + 1 < (int)g.lessons.size()) {
        ++buttonCount;
    }
    if (g.resMode == 1) ++buttonCount;
    ++buttonCount; // 回到首页
    int totalW = buttonCount * bw + (buttonCount - 1) * S(10);
    int bx = x + (cardW - totalW) / 2;
    DrawButton(dc, R(bx, by, bw, S(42)), A_RESULT_RETRY,
               T(L"result", L"retry"), BTN_SECONDARY, true, 14);
    bx += bw + S(10);
    if (g.resMode == 0 && g.resPassed && g.currentLesson + 1 < (int)g.lessons.size()) {
        DrawButton(dc, R(bx, by, bw, S(42)), A_RESULT_NEXT,
                   T(L"result", L"next"), BTN_PRIMARY, true, 14);
        bx += bw + S(10);
    } else if (g.resMode == 1) {
        DrawButton(dc, R(bx, by, bw, S(42)), A_RESULT_NEW_ARTICLE,
                   T(L"result", L"article_new"), BTN_PRIMARY, true, 14);
        bx += bw + S(10);
    }
    DrawButton(dc, R(bx, by, bw, S(42)), A_RESULT_HOME,
               T(L"result", L"home"), BTN_GHOST, true, 14);
}

// ---------------- 文章 ----------------
static WString JoinPages(const std::vector<WString>& pages) {
    WString out;
    for (size_t i = 0; i < pages.size(); ++i) {
        if (i) out += L" ";
        out += pages[i];
    }
    return out;
}

static void SetArticleStatus(const WString& text, bool error) {
    g.articleStatus = text;
    g.articleStatusError = error;
}

static void SetArticle(const WString& raw, const WString& name) {
    WString text = Trim(raw);
    if (text.empty()) {
        SetArticleStatus(T(L"article", L"empty_article"), true);
        return;
    }
    if (!g.pinyinReady) {
        g.articleRaw.clear();
        g.articleText.clear();
        g.articlePages.clear();
        SetArticleStatus(T(L"error", L"load_pinyin"), true);
        return;
    }

    size_t originalSize = text.size();
    // 超长文件先截断，避免为了 12000 字去转换几 MB。
    if (text.size() > 200000) text = text.substr(0, 200000);

    int chinese = 0, skipped = 0;
    WString converted = g.pinyin.Convert(text, chinese, skipped, KEYZEN_MAX_ARTICLE);
    if (converted.size() < 8) {
        g.articleRaw.clear();
        g.articleText.clear();
        g.articlePages.clear();
        SetArticleStatus(T(L"article", L"empty_article"), true);
        return;
    }

    g.articleRaw = text;
    g.articleText = converted;
    g.articlePages = SplitPages(converted, 220);
    g.articleText = JoinPages(g.articlePages);
    g.articlePage = 0;
    g.articleChinese = chinese;
    g.articleSkipped = skipped;
    g.articleTruncated = (originalSize > KEYZEN_MAX_ARTICLE);
    g.articleName = name;

    WString status;
    if (chinese > 0) status = T(L"article", L"converted_note");
    if (skipped > 0) {
        if (!status.empty()) status += L"  ";
        std::vector<WString> a;
        a.push_back(IntToString(skipped));
        status += TF(L"article", L"skipped", a);
    }
    if (g.articleTruncated) {
        if (!status.empty()) status += L"  ";
        std::vector<WString> a;
        a.push_back(IntToString(KEYZEN_MAX_ARTICLE));
        status += TF(L"article", L"truncated", a);
    }
    SetArticleStatus(status, false);
    InvalidateAll();
}

static WString ReadClipboardText() {
    WString out;
    if (!OpenClipboard(g.hwnd)) return out;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (h) {
        const wchar_t* p = (const wchar_t*)GlobalLock(h);
        if (p) {
            out = p;
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return out;
}

static bool OpenFileDialog(bool epub, WString& outPath) {
    wchar_t file[1024];
    file[0] = 0;
    WString filter;
    filter += T(L"article", L"filter_txt");
    filter += L" (*.txt)";
    filter.push_back(0);
    filter += L"*.txt";
    filter.push_back(0);
    filter += T(L"article", L"filter_epub");
    filter += L" (*.epub)";
    filter.push_back(0);
    filter += L"*.epub";
    filter.push_back(0);
    filter += T(L"article", L"filter_all");
    filter.push_back(0);
    filter += L"*.*";
    filter.push_back(0);
    filter.push_back(0);

    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.hwnd;
    ofn.lpstrFilter = filter.c_str();
    ofn.lpstrFile = file;
    ofn.nMaxFile = 1024;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrDefExt = epub ? L"epub" : L"txt";
    if (!GetOpenFileNameW(&ofn)) return false;
    outPath = file;
    return true;
}

static void ImportArticleFile(bool epub) {
    WString path;
    if (!OpenFileDialog(epub, path)) return;
    WString text, err;
    bool ok = epub ? LoadEpubFile(path, text, err) : LoadTxtFile(path, text, err);
    if (!ok) {
        WString msg = err == L"limit" ? T(L"error", L"file_too_big")
                     : (epub ? T(L"error", L"epub_no_zip")
                             : T(L"error", L"file_open"));
        SetArticleStatus(msg, true);
        InvalidateAll();
        return;
    }
    // 文件名作为标题，取最后一段路径。
    WString name = path;
    size_t slash = name.find_last_of(L"\\/");
    if (slash != WString::npos) name = name.substr(slash + 1);
    SetArticle(text, name);
}

static void DrawArticle(HDC dc) {
    DrawHeader(dc, true);

    RECT title = R(S(48), S(86), S(520), S(36));
    DrawTextRect(dc, T(L"article", L"title"), title, GetFont(S(30), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT sub = R(S(48), S(126), S(560), S(34));
    DrawTextRect(dc, T(L"article", L"subtitle"), sub, GetFont(S(12), false, false),
                 C_SOFT, DT_LEFT | DT_TOP | DT_WORDBREAK);

    int margin = S(48);
    int rightW = S(352);
    int leftW = g.width - margin * 2 - rightW - S(22);
    int top = S(174);

    // 导入按钮
    int bw = (leftW - S(24)) / 4;
    DrawButton(dc, R(margin, top, bw, S(38)), A_ARTICLE_TXT,
               T(L"article", L"import_txt"), BTN_SECONDARY, true, 12);
    DrawButton(dc, R(margin + bw + S(8), top, bw, S(38)), A_ARTICLE_EPUB,
               T(L"article", L"import_epub"), BTN_SECONDARY, true, 12);
    DrawButton(dc, R(margin + (bw + S(8)) * 2, top, bw, S(38)), A_ARTICLE_CLIP,
               T(L"article", L"clipboard"), BTN_SECONDARY, true, 12);
    DrawButton(dc, R(margin + (bw + S(8)) * 3, top, bw, S(38)), A_ARTICLE_SAMPLE,
               T(L"article", L"sample"), BTN_SECONDARY, true, 12);

    int previewTop = top + S(50);
    int previewH = S(270);
    RECT preview = R(margin, previewTop, leftW, previewH);
    RoundFill(dc, preview, S(14), C_SURFACE, C_LINE);
    RECT ph = R(preview.left + S(18), preview.top + S(14), leftW - S(36), S(22));
    DrawTextRect(dc, T(L"article", L"preview_title"), ph, GetFont(S(12), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    WString previewText = g.articleRaw.empty() ? T(L"article", L"preview_empty")
                                               : g.articleRaw;
    if (previewText.size() > 900) previewText = previewText.substr(0, 900) + L"...";
    RECT pb = R(preview.left + S(18), preview.top + S(44),
                leftW - S(36), previewH - S(64));
    DrawTextRect(dc, previewText, pb, GetFont(S(12), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);

    // 统计
    int statsY = previewTop + previewH + S(10);
    std::vector<WString> sa;
    sa.push_back(IntToString((int)g.articleText.size()));
    WString stat1 = g.articleText.empty() ? T(L"article", L"preview_hint")
                                          : TF(L"article", L"chars", sa);
    WString stat2;
    if (g.articleChinese > 0) {
        std::vector<WString> a;
        a.push_back(IntToString(g.articleChinese));
        stat2 = TF(L"article", L"chinese", a);
    }
    RECT st = R(margin + S(4), statsY, leftW - S(8), S(22));
    DrawTextRect(dc, stat1 + (stat2.empty() ? L"" : L"    " + stat2), st,
                 GetFont(S(11), false, false), C_MUTED,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    if (!g.articleStatus.empty()) {
        RECT as = R(margin + S(4), statsY + S(22), leftW - S(8), S(24));
        DrawTextRect(dc, g.articleStatus, as, GetFont(S(11), false, false),
                     g.articleStatusError ? C_RED : C_ACCENT_DARK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    // 开始
    int startY = g.height - S(92);
    DrawButton(dc, R(margin, startY, leftW, S(46)), A_ARTICLE_START,
               T(L"article", L"start"), BTN_PRIMARY,
               !g.articleText.empty() && !g.apiBusy, 15);

    // API 面板
    int rx = g.width - margin - rightW;
    RECT api = R(rx, top, rightW, g.height - top - S(76));
    RoundFill(dc, api, S(16), C_SURFACE, C_LINE);
    RECT at = R(api.left + S(18), api.top + S(14), rightW - S(36), S(24));
    DrawTextRect(dc, T(L"article", L"api_title"), at, GetFont(S(14), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT kl = R(api.left + S(18), api.top + S(48), rightW - S(36), S(18));
    DrawTextRect(dc, T(L"article", L"api_key"), kl, GetFont(S(10), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT field = R(api.left + S(18), api.top + S(68), rightW - S(36), S(36));
    RoundFill(dc, field, S(8), C_BG, g.apiKeyActive ? C_ACCENT : C_LINE);
    WString keyText = g.apiKey;
    if (keyText.empty() && !g.apiKeyActive) {
        keyText = T(L"article", L"api_key_placeholder");
    }
    DrawTextRect(dc, keyText, R(field.left + S(10), field.top, field.right - field.left - S(16), S(36)),
                 GetFont(S(12), false, true), keyText.empty() ? C_MUTED : C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (g.apiKeyActive && ((GetTickCount() / 500) % 2) == 0) {
        int cx = field.left + S(10) + TextWidth(dc, g.apiKey, GetFont(S(12), false, true));
        if (cx > field.right - S(8)) cx = field.right - S(8);
        DrawLine(dc, cx, field.top + S(9), cx, field.bottom - S(9), C_ACCENT);
    }
    AddHotspot(field, A_ARTICLE_KEY);
    RECT kn = R(api.left + S(18), api.top + S(108), rightW - S(36), S(18));
    DrawTextRect(dc, T(L"article", L"api_key_note"), kn, GetFont(S(9), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT tl = R(api.left + S(18), api.top + S(136), rightW - S(36), S(18));
    DrawTextRect(dc, T(L"article", L"api_topic"), tl, GetFont(S(10), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int chipW = (rightW - S(36) - S(8)) / 2;
    for (size_t i = 0; i < g.topics.size() && i < 6; ++i) {
        int col = (int)i % 2;
        int row = (int)i / 2;
        RECT chip = R(api.left + S(18) + col * (chipW + S(8)),
                      api.top + S(158) + row * S(34), chipW, S(28));
        DrawPill(dc, chip, g.topics[i], g.apiTopic == (int)i,
                 A_API_TOPIC_BASE + (int)i, !g.apiBusy);
    }

    RECT ll = R(api.left + S(18), api.top + S(270), rightW - S(36), S(18));
    DrawTextRect(dc, T(L"article", L"api_language"), ll, GetFont(S(10), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    int lw = (rightW - S(36) - S(8)) / 2;
    DrawPill(dc, R(api.left + S(18), api.top + S(292), lw, S(30)),
             T(L"article", L"lang_zh"), g.apiLang == 0, A_API_LANG_ZH, !g.apiBusy);
    DrawPill(dc, R(api.left + S(18) + lw + S(8), api.top + S(292), lw, S(30)),
             T(L"article", L"lang_en"), g.apiLang == 1, A_API_LANG_EN, !g.apiBusy);

    bool supported = IsApiSupported();
    RECT gen = R(api.left + S(18), api.top + S(338), rightW - S(36), S(40));
    if (supported) {
        DrawButton(dc, gen, A_ARTICLE_GENERATE, T(L"article", L"api_generate"),
                   BTN_PRIMARY, !g.apiBusy, 14);
    } else {
        DrawButton(dc, gen, A_NONE, T(L"article", L"api_generate"),
                   BTN_SECONDARY, false, 14);
    }

    WString status = g.apiBusy ? T(L"article", L"api_busy") : g.apiStatus;
    if (!supported) status = T(L"article", L"xp_api");
    RECT sr = R(api.left + S(18), api.top + S(388), rightW - S(36),
                api.bottom - api.top - S(398));
    DrawTextRect(dc, status, sr, GetFont(S(10), false, false),
                 g.apiStatusError ? C_RED : (supported ? C_ACCENT_DARK : C_MUTED),
                 DT_LEFT | DT_TOP | DT_WORDBREAK);

    DrawFooter(dc, false);
}

// ---------------- 视图切换与流程 ----------------
static bool IsRaceView(View view) {
    return view == VIEW_RACE_MENU || view == VIEW_RACE_LOBBY ||
           view == VIEW_RACE_PLAY || view == VIEW_RACE_RESULT;
}

static void ShowView(View view) {
    if (IsRaceView(g.view) && !IsRaceView(view)) {
        g.race.Stop();
        g.raceStarted = false;
        g.raceLocalDone = false;
        g.raceWinnerSeen = false;
        g.raceIpActive = false;
    }
    if (g.view == VIEW_TYPING && view != VIEW_TYPING && !g.typing.Finished()) {
        g.typing.Pause();
    }
    g.view = view;
    g.hover = -1;
    g.pressed = -1;
    g.mouseDown = false;
    g_hotspots.clear();
    if (view != VIEW_ARTICLE) g.apiKeyActive = false;
    if (view == VIEW_GAME_PLAY) {
        g.lastGameTick = GetTickCount();
        SetTimer(g.hwnd, TIMER_GAME, 33, NULL);
    } else {
        KillTimer(g.hwnd, TIMER_GAME);
    }
    if (IsRaceView(view)) {
        SetTimer(g.hwnd, TIMER_RACE, 100, NULL);
    } else {
        KillTimer(g.hwnd, TIMER_RACE);
    }
    if (view == VIEW_RACE_PLAY) SetFocus(g.hwnd);
    if (view == VIEW_TYPING) SetFocus(g.hwnd);
    InvalidateAll();
}

static void StartLesson(int index) {
    if (index < 0 || index >= (int)g.lessons.size()) return;
    if (!Unlocked(index)) return;
    g.typingMode = 0;
    g.currentLesson = index;
    g.typingTitle = g.lessons[index].title;
    std::vector<WString> a;
    a.push_back(IntToString(index + 1));
    g.typingKicker = TF(L"typing", L"course_kicker", a);
    WString text = GenerateCourseText(g.lessons[index],
                                      GetTickCount() + (unsigned int)index * 7919u);
    g.typing.Reset(text);
    g.articlePage = 0;
    g.flashUntil = 0;
    g.capsWarned = false;
    g.statusText.clear();
    g.statusUntil = 0;
    ShowView(VIEW_TYPING);
}

static void StartArticle() {
    if (g.articlePages.empty()) return;
    g.typingMode = 1;
    g.articlePage = 0;
    g.typingTitle = g.articleName.empty() ? T(L"article", L"title") : g.articleName;
    g.typingKicker = T(L"typing", L"article_kicker");
    g.typing.Reset(g.articleText);
    g.flashUntil = 0;
    g.capsWarned = false;
    g.statusText.clear();
    g.statusUntil = 0;
    ShowView(VIEW_TYPING);
}

static void AdvanceArticlePage() {
    if (g.typingMode != 1 || g.articlePages.empty()) return;
    size_t start = 0;
    for (int i = 0; i < g.articlePage; ++i) start += g.articlePages[i].size() + 1;
    size_t end = start + g.articlePages[g.articlePage].size();
    if (g.articlePage + 1 < (int)g.articlePages.size()) end += 1;
    while (g.typing.Index() >= end && g.articlePage + 1 < (int)g.articlePages.size()) {
        ++g.articlePage;
        start = end;
        end = start + g.articlePages[g.articlePage].size();
        if (g.articlePage + 1 < (int)g.articlePages.size()) end += 1;
    }
}

static void FinishTyping() {
    if (g.typing.Target().empty()) return;
    if (!g.typing.Finished() && g.typing.Index() < g.typing.Target().size()) return;
    g.resWpm = g.typing.Wpm();
    g.resAccuracy = g.typing.Accuracy();
    g.resErrors = g.typing.Errors();
    g.resTime = g.typing.ElapsedMs();
    g.resCompleted = g.typing.Index() >= g.typing.Target().size();
    g.resWeak = g.typing.WrongKeys();
    g.resMode = g.typingMode;

    if (g.resMode == 0) {
        g.resPassed = g.resCompleted && g.resAccuracy >= 90;
        if (g.resPassed) {
            g.passed[g.currentLesson] = true;
            if (g.resWpm > g.bestWpm[g.currentLesson]) {
                g.bestWpm[g.currentLesson] = g.resWpm;
            }
        }
    } else {
        g.resPassed = g.resCompleted;
    }
    if (g.resCompleted) UpdateStreakAndTime(g.resTime);
    SaveProgress();
    ShowView(VIEW_RESULT);
}

static void HandleTypingChar(wchar_t ch) {
    if (g.view != VIEW_TYPING) return;
    if (ch < 32 || ch > 126) {
        g.statusText = T(L"typing", L"ime");
        g.statusUntil = GetTickCount() + 3500;
        g.statusError = false;
        InvalidateAll();
        return;
    }
    if (g.typing.Finished()) return;
    bool ok = g.typing.Type(ch);
    if (!ok) {
        g.flashUntil = GetTickCount() + 220;
        InvalidateAll();
        return;
    }
    if (g.typing.Finished()) {
        FinishTyping();
        return;
    }
    if (g.typingMode == 1) AdvanceArticlePage();
    InvalidateAll();
}

// ---------------- 弹幕游戏 ----------------
static void DrawGameMenu(HDC dc) {
    DrawHeader(dc, true);

    RECT title = R(S(48), S(86), S(540), S(40));
    DrawTextRect(dc, T(L"game", L"title"), title, GetFont(S(30), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT sub = R(S(48), S(126), S(620), S(40));
    DrawTextRect(dc, T(L"game", L"subtitle"), sub, GetFont(S(12), false, false),
                 C_SOFT, DT_LEFT | DT_TOP | DT_WORDBREAK);

    int cardW = S(760);
    if (cardW > g.width - S(96)) cardW = g.width - S(96);
    RECT card = R((g.width - cardW) / 2, S(190), cardW, S(400));
    RoundFill(dc, card, S(18), C_SURFACE, C_LINE);

    int left = card.left + S(32);
    int top = card.top + S(28);
    RECT ml = R(left, top, S(260), S(20));
    DrawTextRect(dc, T(L"game", L"mode"), ml, GetFont(S(11), true, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    int pw = S(200);
    DrawPill(dc, R(left, top + S(24), pw, S(38)), T(L"game", L"mode_en"),
             g.gameMode == 0, A_GAME_MODE_EN, true);
    DrawPill(dc, R(left + pw + S(10), top + S(24), pw, S(38)),
             T(L"game", L"mode_py"), g.gameMode == 1, A_GAME_MODE_PY, true);

    RECT dl = R(left, top + S(86), S(260), S(20));
    DrawTextRect(dc, T(L"game", L"difficulty"), dl, GetFont(S(11), true, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    const wchar_t* diffKeys[3] = { L"easy", L"normal", L"hard" };
    for (int i = 0; i < 3; ++i) {
        DrawPill(dc, R(left + i * (S(138) + S(8)), top + S(110), S(138), S(36)),
                 T(L"game", diffKeys[i]), g.gameDifficulty == i,
                 A_GAME_DIFF_BASE + i, true);
    }

    RECT note1 = R(left, top + S(172), cardW - S(64), S(48));
    WString note = g.gameMode == 0 ? T(L"game", L"en_meaning_note")
                                   : T(L"game", L"py_note");
    DrawTextRect(dc, note + L"  " + T(L"game", L"tip"), note1,
                 GetFont(S(11), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);

    DrawButton(dc, R(left, card.bottom - S(70), S(220), S(44)), A_GAME_START,
               T(L"game", L"start"), BTN_PRIMARY, true, 15);

    // 右侧示意：从当前词库里取词，不在代码里写死内容。
    RECT demo = R(card.right - S(250), card.top + S(28), S(218), S(300));
    RoundFill(dc, demo, S(12), C_GAME_BG, C_GAME_BG);
    std::vector<WordPair> samples;
    for (size_t i = 0; i < g.gameEn.size() && samples.size() < 2; ++i) samples.push_back(g.gameEn[i]);
    for (size_t i = 0; i < g.gamePy.size() && samples.size() < 3; ++i) samples.push_back(g.gamePy[i]);
    for (int i = 0; i < 3; ++i) {
        int y = demo.top + S(40) + i * S(74);
        RECT b = R(demo.left + S(20), y, S(178), S(52));
        RoundFill(dc, b, S(9), C_SURFACE, C_LINE);
        WString w = i < (int)samples.size() ? samples[i].text : WString();
        WString mm = i < (int)samples.size() ? samples[i].meaning : WString();
        DrawTextRect(dc, w, R(b.left, b.top + S(5), b.right - b.left, S(24)),
                     GetFont(S(13), true, true), C_INK,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DrawTextRect(dc, mm, R(b.left, b.top + S(27), b.right - b.left, S(18)),
                     GetFont(S(10), false, false), C_MUTED,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    DrawTextRect(dc, T(L"app", L"logo"), R(demo.left + S(88), demo.bottom - S(54), S(42), S(42)),
                 GetFont(S(24), true, true), C_ACCENT,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void DrawGamePlay(HDC dc) {
    Fill(dc, R(0, 0, g.width, g.height), C_GAME_BG);

    // 顶部数据
    struct TopItem { WString label; WString value; };
    TopItem items[4];
    items[0].label = T(L"game", L"score");
    items[0].value = IntToString(g.game.Score());
    items[1].label = T(L"game", L"combo");
    items[1].value = TF(L"game", L"combo_value",
                            std::vector<WString>(1, IntToString(g.game.Combo())));
    items[2].label = T(L"game", L"wpm");
    items[2].value = IntToString(g.game.Wpm());
    items[3].label = T(L"game", L"accuracy");
    items[3].value = IntToString(g.game.Accuracy()) + L"%";

    for (int i = 0; i < 4; ++i) {
        int x = S(48) + i * S(140);
        RECT lb = R(x, S(14), S(130), S(16));
        DrawTextRect(dc, items[i].label, lb, GetFont(S(9), false, false),
                     C_GAME_DIM, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        RECT vb = R(x, S(30), S(130), S(26));
        DrawTextRect(dc, items[i].value, vb, GetFont(S(18), true, true),
                     C_GAME_TEXT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    // 生命
    int lx = g.width - S(48) - S(120);
    RECT ll = R(lx, S(14), S(120), S(16));
    DrawTextRect(dc, T(L"game", L"lives"), ll, GetFont(S(9), false, false),
                 C_GAME_DIM, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    for (int i = 0; i < g.game.Lives(); ++i) {
        RECT life = R(lx + S(120) - S(16) - i * S(18), S(34), S(12), S(12));
        RoundFill(dc, life, S(4), C_ACCENT, C_ACCENT);
    }

    RECT esc = R(g.width - S(180), S(54), S(132), S(18));
    DrawTextRect(dc, T(L"game", L"esc_hint"), esc, GetFont(S(9), false, false),
                 C_GAME_DIM, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    // 画布
    RECT canvas = R(S(40), S(82), g.width - S(80), g.height - S(132));
    RoundFill(dc, canvas, S(14), RGB(20, 36, 40), C_GAME_LINE);
    // 背景网格
    for (int x = canvas.left + S(40); x < canvas.right; x += S(48)) {
        DrawLine(dc, x, canvas.top + S(8), x, canvas.bottom - S(8), RGB(27, 44, 48));
    }
    for (int y = canvas.top + S(40); y < canvas.bottom; y += S(48)) {
        DrawLine(dc, canvas.left + S(8), y, canvas.right - S(8), y, RGB(27, 44, 48));
    }

    int target = g.game.Target();
    const std::vector<Bullet>& bullets = g.game.Bullets();
    HFONT mono = GetFont(S(14), true, true);
    HFONT small = GetFont(S(10), false, false);
    for (size_t i = 0; i < bullets.size(); ++i) {
        if (!bullets[i].alive) continue;
        int tw = TextWidth(dc, bullets[i].text, mono);
        int mw = TextWidth(dc, bullets[i].meaning, small);
        int bw = (tw > mw ? tw : mw) + S(28);
        if (bw < S(96)) bw = S(96);
        int bh = S(52);
        int x = canvas.left + (int)(bullets[i].x * (float)(canvas.right - canvas.left - bw));
        int y = canvas.top + (int)(bullets[i].y * (float)(canvas.bottom - canvas.top));
        RECT b = R(x, y, bw, bh);
        bool isTarget = ((int)i == target);
        RoundFill(dc, b, S(9), isTarget ? C_ACCENT_SOFT : RGB(241, 236, 224),
                  isTarget ? C_ACCENT : C_LINE);
        if (isTarget) {
            RECT mark = R(b.left, b.top + S(10), S(4), bh - S(20));
            Fill(dc, mark, C_ACCENT);
        }
        DrawTextRect(dc, bullets[i].text,
                     R(b.left + S(6), b.top + S(5), bw - S(12), S(24)),
                     mono, C_INK, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DrawTextRect(dc, bullets[i].meaning,
                     R(b.left + S(6), b.top + S(27), bw - S(12), S(18)),
                     small, C_MUTED, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    // 固定炮台：一个放大的键帽，位置不变。
    int px = (canvas.left + canvas.right) / 2;
    int py = canvas.bottom - S(42);
    RECT barrel = R(px - S(4), py - S(26), S(8), S(32));
    RoundFill(dc, barrel, S(4), C_ACCENT, C_ACCENT);
    RECT base = R(px - S(44), py, S(88), S(18));
    RoundFill(dc, base, S(8), C_ACCENT_DARK, C_ACCENT);
    RECT cap = R(px - S(28), py - S(54), S(56), S(36));
    RoundFill(dc, cap, S(8), C_SURFACE, C_ACCENT);
    DrawTextRect(dc, T(L"app", L"logo"), cap, GetFont(S(17), true, true), C_ACCENT,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // 输入：显示目标词，已经打对的部分亮，剩下的一半暗。
    WString input = g.game.Input();
    if (!input.empty()) {
        WString typed = input;
        WString rest;
        if (target >= 0 && target < (int)bullets.size()) {
            const WString& full = bullets[target].text;
            if (input.size() <= full.size()) rest = full.substr(input.size());
        }
        HFONT inf = GetFont(S(22), true, true);
        int tw = TextWidth(dc, typed, inf);
        int rw = TextWidth(dc, rest, inf);
        int ix = (canvas.left + canvas.right - tw - rw) / 2;
        int iy = canvas.bottom - S(146);
        DrawTextRect(dc, typed, R(ix, iy, tw + S(2), S(30)), inf, C_ACCENT_SOFT,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (!rest.empty()) {
            DrawTextRect(dc, rest, R(ix + tw, iy, rw + S(2), S(30)), inf, C_GAME_DIM,
                         DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }
    } else {
        RECT ir = R(canvas.left + S(20), canvas.bottom - S(142),
                    canvas.right - canvas.left - S(40), S(24));
        DrawTextRect(dc, T(L"game", L"input"), ir, GetFont(S(11), false, false),
                     C_GAME_DIM, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    if (g.game.Flash() > 0 && input.empty()) {
        RECT wr = R(canvas.left + S(20), canvas.bottom - S(170),
                    canvas.right - canvas.left - S(40), S(20));
        DrawTextRect(dc, T(L"game", L"no_target"), wr, GetFont(S(10), false, false),
                     RGB(248, 140, 120), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    if (g.game.Paused()) {
        RECT ov = R(canvas.left, canvas.top, canvas.right - canvas.left,
                    canvas.bottom - canvas.top);
        Fill(dc, ov, RGB(16, 29, 33));
        DrawTextRect(dc, T(L"game", L"paused"), ov, GetFont(S(26), true, false),
                     C_GAME_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

static void StartGame() {
    if (g.gameMode == 0 && g.gameEn.empty()) return;
    if (g.gameMode == 1 && g.gamePy.empty()) return;
    const std::vector<WordPair>& words = (g.gameMode == 0) ? g.gameEn : g.gamePy;
    g.game.Start(words, g.gameMode, g.gameDifficulty, GetTickCount());
    g.gameFocusPaused = false;
    ShowView(VIEW_GAME_PLAY);
}

static void FinishGame() {
    ShowView(VIEW_GAME_OVER);
}

static void DrawGameOver(HDC dc) {
    Fill(dc, R(0, 0, g.width, g.height), C_GAME_BG);
    int cardW = S(620);
    int cardH = S(420);
    RECT card = R((g.width - cardW) / 2, (g.height - cardH) / 2, cardW, cardH);
    RoundFill(dc, card, S(18), C_SURFACE, C_LINE);

    RECT title = R(card.left + S(30), card.top + S(34), cardW - S(60), S(40));
    DrawTextRect(dc, T(L"game", L"over"), title, GetFont(S(30), true, false),
                 C_INK, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    std::vector<WString> a;
    a.push_back(IntToString(g.game.Score()));
    a.push_back(IntToString(g.game.Killed()));
    a.push_back(IntToString(g.game.Accuracy()) + L"%");
    WString note = TF(L"game", L"over_note", a);
    RECT nr = R(card.left + S(40), card.top + S(84), cardW - S(80), S(30));
    DrawTextRect(dc, note, nr, GetFont(S(13), false, false), C_SOFT,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    int metricsY = card.top + S(140);
    struct Item { WString label; WString value; };
    Item items[3];
    items[0].label = T(L"game", L"score");
    items[0].value = IntToString(g.game.Score());
    items[1].label = T(L"game", L"wpm");
    items[1].value = IntToString(g.game.Wpm());
    items[2].label = T(L"game", L"accuracy");
    items[2].value = IntToString(g.game.Accuracy()) + L"%";
    int cellW = (cardW - S(80)) / 3;
    for (int i = 0; i < 3; ++i) {
        RECT cell = R(card.left + S(40) + cellW * i, metricsY, cellW, S(80));
        if (i > 0) DrawLine(dc, cell.left, cell.top + S(8), cell.left,
                            cell.bottom - S(8), C_LINE);
        DrawTextRect(dc, items[i].label,
                     R(cell.left + S(12), cell.top + S(6), cellW - S(20), S(18)),
                     GetFont(S(10), false, false), C_MUTED,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextRect(dc, items[i].value,
                     R(cell.left + S(12), cell.top + S(28), cellW - S(20), S(38)),
                     GetFont(S(26), true, true), C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    DrawButton(dc, R(card.left + cardW / 2 - S(220), card.bottom - S(82), S(200), S(44)),
               A_GAME_RESTART, T(L"game", L"restart"), BTN_PRIMARY, true, 14);
    DrawButton(dc, R(card.left + cardW / 2 + S(20), card.bottom - S(82), S(200), S(44)),
               A_GAME_MENU, T(L"game", L"menu"), BTN_SECONDARY, true, 14);
}

// ---------------- 设置与帮助 ----------------
static void DrawToggle(HDC dc, RECT r, bool on) {
    COLORREF bg = on ? C_ACCENT : RGB(206, 197, 183);
    RoundFill(dc, r, r.bottom - r.top, bg, bg);
    int d = r.bottom - r.top - S(6);
    int x = on ? r.right - d - S(3) : r.left + S(3);
    RECT knob = R(x, r.top + S(3), d, d);
    RoundFill(dc, knob, d, C_SURFACE, C_SURFACE);
}

// ---------------- 联机比赛 ----------------
static WString RaceStatusText() {
    if (g.raceStatus.empty()) return T(L"race", L"status_idle");
    WString value = T(L"race", L"status_" + g.raceStatus);
    if (!value.empty() && value[0] == L'[') return T(L"race", L"status_error");
    return value;
}

static WString RaceSampleText() {
    WString text = T(L"race", L"sample");
    if (text.size() < 20 || text[0] == L'[') {
        text = L"the quick brown fox jumps over the lazy dog while the sun sets "
               L"behind the quiet hills and a cool wind moves across the open field";
        if (g.lessons.size() > 19) {
            WString generated = GenerateCourseText(g.lessons[19],
                                                   GetTickCount() + 7919u);
            if (generated.size() >= 40) text = generated;
        }
    }
    WString out;
    for (size_t i = 0; i < text.size(); ++i) {
        wchar_t ch = text[i];
        if (ch >= 32 && ch <= 126) out.push_back(ch);
        else if (ch == L'\r' || ch == L'\n') out.push_back(L' ');
    }
    return Trim(out);
}

static void BeginRace(const WString& text) {
    g.raceText = text;
    g.raceTyping.Reset(text);
    g.raceStarted = true;
    g.raceLocalDone = false;
    g.raceWinnerSeen = false;
    g.raceWinnerAt = 0;
    g.raceStartAt = GetTickCount() + 3000;
    g.raceLastSend = 0;
    ShowView(VIEW_RACE_PLAY);
}

static void RefreshRace() {
    if (g.view != VIEW_RACE_MENU && g.view != VIEW_RACE_LOBBY &&
        g.view != VIEW_RACE_PLAY && g.view != VIEW_RACE_RESULT) {
        return;
    }
    RaceSnapshot snapshot;
    g.race.Snapshot(snapshot);
    g.racePlayers = snapshot.players;
    g.raceHostFlag = snapshot.host;
    g.raceWinnerId = snapshot.winnerId;
    if (!snapshot.status.empty()) g.raceStatus = snapshot.status;

    if (g.view == VIEW_RACE_LOBBY && snapshot.started && !g.raceStarted) {
        BeginRace(snapshot.text);
        return;
    }
    if (g.view == VIEW_RACE_PLAY) {
        if (snapshot.hasWinner && !g.raceWinnerSeen) {
            g.raceWinnerSeen = true;
            g.raceWinnerAt = GetTickCount();
        }
        if (g.raceWinnerSeen && g.raceWinnerAt &&
            GetTickCount() - g.raceWinnerAt > 900) {
            ShowView(VIEW_RACE_RESULT);
            return;
        }
    }
}

static bool RacePlayerLess(const RacePlayer& a, const RacePlayer& b) {
    if (a.finished != b.finished) return a.finished;
    if (a.finished && b.finished) return a.finishMs < b.finishMs;
    if (a.progress != b.progress) return a.progress > b.progress;
    return a.id < b.id;
}

static void DrawRaceProgressList(HDC dc, RECT card) {
    RoundFill(dc, card, S(14), C_SURFACE, C_LINE);
    RECT title = R(card.left + S(18), card.top + S(16),
                   card.right - card.left - S(36), S(22));
    DrawTextRect(dc, T(L"race", L"live_progress"), title, GetFont(S(12), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    if (g.racePlayers.empty()) {
        RECT empty = R(card.left + S(18), card.top + S(54),
                       card.right - card.left - S(36), S(40));
        DrawTextRect(dc, T(L"race", L"no_players"), empty, GetFont(S(10), false, false),
                     C_MUTED, DT_LEFT | DT_TOP | DT_WORDBREAK);
        return;
    }

    int y = card.top + S(48);
    int rowH = S(38);
    int shown = 0;
    for (size_t i = 0; i < g.racePlayers.size() && shown < 8; ++i, ++shown) {
        const RacePlayer& p = g.racePlayers[i];
        if (i > 0) DrawLine(dc, card.left + S(18), y - S(4),
                            card.right - S(18), y - S(4), C_LINE);
        RECT name = R(card.left + S(18), y, card.right - card.left - S(36), S(16));
        WString label = p.name;
        if (p.local) label += L"  " + T(L"race", L"you");
        DrawTextRect(dc, label, name, GetFont(S(10), true, false),
                     p.local ? C_ACCENT_DARK : C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        RECT meta = R(card.left + S(18), y + S(2), card.right - card.left - S(36), S(16));
        WString right = p.finished ? T(L"race", L"finished")
                       : TF(L"race", L"progress", Args2(IntToString(p.progress),
                                                        IntToString((int)g.raceText.size())));
        DrawTextRect(dc, right, meta, GetFont(S(8), false, true), C_MUTED,
                     DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        RECT track = R(card.left + S(18), y + S(26), card.right - card.left - S(36), S(5));
        RoundFill(dc, track, S(2), C_SURFACE2, C_SURFACE2);
        double frac = g.raceText.empty() ? 0.0
                      : (double)p.progress / (double)g.raceText.size();
        if (frac > 1.0) frac = 1.0;
        if (frac > 0.001) {
            RECT fill = R(track.left, track.top, (int)((track.right - track.left) * frac), S(5));
            RoundFill(dc, fill, S(2), p.local ? C_ACCENT : C_MUTED,
                      p.local ? C_ACCENT : C_MUTED);
        }
        y += rowH;
    }
}

static void DrawRaceTextPanel(HDC dc, RECT panel) {
    RoundFill(dc, panel, S(14), C_SURFACE, C_LINE);
    HFONT mono = GetFont(S(21), false, true);
    UseFont(dc, mono);
    SIZE msz;
    GetTextExtentPoint32W(dc, L"M", 1, &msz);
    int charW = msz.cx;
    if (charW < 1) charW = S(12);
    int lineH = S(34);
    int padX = S(22);
    int padY = S(18);
    int cols = (panel.right - panel.left - padX * 2) / charW;
    int maxLines = (panel.bottom - panel.top - padY * 2) / lineH;
    if (maxLines < 1) maxLines = 1;
    std::vector<TextLine> lines;
    WrapPage(g.raceText, cols, lines);
    int visible = (int)lines.size();
    if (visible > maxLines) visible = maxLines;
    int blockH = visible * lineH;
    int textTop = panel.top + (panel.bottom - panel.top - blockH) / 2;
    if (textTop < panel.top + padY) textTop = panel.top + padY;

    SetBkMode(dc, TRANSPARENT);
    size_t index = g.raceTyping.Index();
    for (size_t li = 0; li < lines.size() && (int)li < maxLines; ++li) {
        int y = textTop + (int)li * lineH;
        for (size_t k = lines[li].start; k < lines[li].end; ++k) {
            int col = (int)(k - lines[li].start);
            int x = panel.left + padX + col * charW;
            wchar_t ch = g.raceText[k];
            bool done = k < index;
            bool current = (k == index);
            COLORREF fg = done ? RGB(154, 146, 133) : C_INK;
            if (current) {
                RECT bg = R(x - S(2), y + S(3), charW + S(4), lineH - S(8));
                RoundFill(dc, bg, S(5), C_ACCENT_SOFT, C_ACCENT_SOFT);
                fg = C_ACCENT_DARK;
            }
            if (ch != L' ') {
                SetTextColor(dc, fg);
                TextOutW(dc, x, y, &ch, 1);
            } else if (current) {
                RECT bar = R(x, y + lineH - S(11), charW - S(2), S(3));
                Fill(dc, bar, C_ACCENT);
            }
        }
    }

    if (GetTickCount() < g.raceStartAt) {
        DWORD left = g.raceStartAt - GetTickCount();
        int sec = (int)((left + 999) / 1000);
        RECT overlay = R(panel.left + S(40), panel.top + S(34),
                         panel.right - panel.left - S(80), panel.bottom - panel.top - S(68));
        RoundFill(dc, overlay, S(12), RGB(255, 253, 248), C_ACCENT);
        RECT number = R(overlay.left, overlay.top + S(18),
                        overlay.right - overlay.left, S(64));
        DrawTextRect(dc, IntToString(sec), number, GetFont(S(46), true, true),
                     C_ACCENT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        RECT ready = R(overlay.left, overlay.bottom - S(46),
                       overlay.right - overlay.left, S(24));
        DrawTextRect(dc, T(L"race", L"countdown"), ready, GetFont(S(12), false, false),
                     C_MUTED, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else if (g.raceLocalDone) {
        RECT done = R(panel.left + S(16), panel.bottom - S(36),
                      panel.right - panel.left - S(32), S(24));
        RoundFill(dc, done, S(8), C_ACCENT_SOFT, C_ACCENT_SOFT);
        DrawTextRect(dc, T(L"race", L"local_done"), done, GetFont(S(11), false, false),
                     C_ACCENT_DARK, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

static void DrawRaceStats(HDC dc, int top) {
    int margin = S(48);
    int w = g.width - margin * 2 - S(264);
    int cellW = w / 4;
    struct Item { WString label; WString value; };
    Item items[4];
    items[0].label = T(L"race", L"wpm");
    items[0].value = IntToString(g.raceTyping.Wpm());
    items[1].label = T(L"race", L"accuracy");
    items[1].value = IntToString(g.raceTyping.Accuracy()) + L"%";
    items[2].label = T(L"race", L"time");
    items[2].value = FormatClock(g.raceTyping.ElapsedMs());
    items[3].label = T(L"race", L"errors");
    items[3].value = IntToString(g.raceTyping.Errors());
    for (int i = 0; i < 4; ++i) {
        RECT cell = R(margin + cellW * i, top, cellW, S(50));
        if (i > 0) DrawLine(dc, cell.left, cell.top + S(8), cell.left,
                            cell.bottom - S(8), C_LINE);
        DrawTextRect(dc, items[i].label,
                     R(cell.left + S(16), cell.top + S(4), cellW - S(22), S(14)),
                     GetFont(S(9), false, false), C_MUTED,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextRect(dc, items[i].value,
                     R(cell.left + S(16), cell.top + S(20), cellW - S(22), S(24)),
                     GetFont(S(18), true, true), C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
}

static void DrawRaceMenu(HDC dc) {
    DrawHeader(dc, true);
    RECT title = R(S(48), S(86), S(560), S(40));
    DrawTextRect(dc, T(L"race", L"title"), title, GetFont(S(30), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT sub = R(S(48), S(128), S(640), S(24));
    DrawTextRect(dc, T(L"race", L"subtitle"), sub, GetFont(S(12), false, false),
                 C_SOFT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int margin = S(48);
    int cardW = S(548);
    int cardH = S(374);
    RECT card = R(margin, S(166), cardW, cardH);
    RoundFill(dc, card, S(16), C_SURFACE, C_LINE);

    RECT nameLabel = R(card.left + S(24), card.top + S(20), cardW - S(48), S(16));
    DrawTextRect(dc, T(L"race", L"name"), nameLabel, GetFont(S(9), true, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT nameValue = R(card.left + S(24), card.top + S(38), cardW - S(48), S(24));
    DrawTextRect(dc, g.raceName, nameValue, GetFont(S(14), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT ipLabel = R(card.left + S(24), card.top + S(78), cardW - S(48), S(16));
    DrawTextRect(dc, T(L"race", L"address"), ipLabel, GetFont(S(9), true, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT ipBox = R(card.left + S(24), card.top + S(96), S(300), S(36));
    RoundFill(dc, ipBox, S(7), C_SURFACE2, g.raceIpActive ? C_ACCENT : C_LINE);
    RECT ipText = R(ipBox.left + S(12), ipBox.top + S(6), ipBox.right - ipBox.left - S(24), S(24));
    DrawTextRect(dc, g.raceIp, ipText, GetFont(S(13), false, true),
                 g.raceIp.empty() ? C_MUTED : C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    if (g.raceIpActive && (GetTickCount() / 500) % 2 == 0) {
        int w = TextWidth(dc, g.raceIp, GetFont(S(13), false, true));
        RECT caret = R(ipBox.left + S(12) + w + S(2), ipBox.top + S(9), S(2), S(18));
        Fill(dc, caret, C_ACCENT);
    }
    AddHotspot(ipBox, A_RACE_IP);
    RECT ipHint = R(card.left + S(24), card.top + S(138), cardW - S(48), S(16));
    DrawTextRect(dc, T(L"race", L"ip_hint"), ipHint, GetFont(S(9), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hostBtn = R(card.left + S(24), card.top + S(178), S(220), S(40));
    RECT joinBtn = R(card.left + S(256), card.top + S(178), S(220), S(40));
    DrawButton(dc, hostBtn, A_RACE_HOST, T(L"race", L"host"), BTN_PRIMARY, true, 13);
    DrawButton(dc, joinBtn, A_RACE_JOIN, T(L"race", L"join"), BTN_SECONDARY, true, 13);

    RECT status = R(card.left + S(24), card.top + S(238), cardW - S(48), S(38));
    DrawTextRect(dc, RaceStatusText(), status, GetFont(S(10), false, false),
                 (g.raceStatus == L"error" || g.raceStatus == L"closed")
                     ? C_RED : C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);

    RECT right = R(margin + cardW + S(20), S(166),
                   g.width - margin * 2 - cardW - S(20), cardH);
    RoundFill(dc, right, S(16), C_SURFACE2, C_LINE);
    RECT rt = R(right.left + S(22), right.top + S(20), right.right - S(44), S(24));
    DrawTextRect(dc, T(L"race", L"howto"), rt, GetFont(S(13), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    int y = right.top + S(58);
    for (int i = 1; i <= 3; ++i) {
        WString key = L"howto_" + IntToString(i);
        RECT line = R(right.left + S(22), y, right.right - right.left - S(44), S(38));
        DrawTextRect(dc, T(L"race", key), line, GetFont(S(10), false, false), C_SOFT,
                     DT_LEFT | DT_TOP | DT_WORDBREAK);
        y += S(46);
    }
    RECT local = R(right.left + S(22), right.bottom - S(78), right.right - right.left - S(44), S(18));
    DrawTextRect(dc, T(L"race", L"local_ip"), local, GetFont(S(9), true, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    WString addr = g.raceLocalIp + L":47821";
    RECT addrRect = R(right.left + S(22), right.bottom - S(58), right.right - right.left - S(44), S(22));
    DrawTextRect(dc, addr, addrRect, GetFont(S(13), false, true), C_ACCENT_DARK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT note = R(right.left + S(22), right.bottom - S(26), right.right - right.left - S(44), S(16));
    DrawTextRect(dc, T(L"race", L"network_note"), note, GetFont(S(8), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    DrawFooter(dc, false);
}

static void DrawRaceLobby(HDC dc) {
    DrawHeader(dc, true);
    RECT title = R(S(48), S(86), S(560), S(40));
    DrawTextRect(dc, T(L"race", L"lobby_title"), title, GetFont(S(30), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT sub = R(S(48), S(128), S(700), S(24));
    WString subText = T(L"race", L"lobby_sub");
    DrawTextRect(dc, subText, sub, GetFont(S(12), false, false), C_SOFT,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int margin = S(48);
    int cardW = S(548);
    RECT card = R(margin, S(166), cardW, S(360));
    RoundFill(dc, card, S(16), C_SURFACE, C_LINE);
    RECT ct = R(card.left + S(22), card.top + S(18), cardW - S(44), S(22));
    DrawTextRect(dc, T(L"race", L"players"), ct, GetFont(S(13), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT addr = R(card.left + S(22), card.top + S(44), cardW - S(44), S(18));
    DrawTextRect(dc, g.raceLocalIp + L":47821", addr, GetFont(S(9), false, true),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int y = card.top + S(76);
    if (g.racePlayers.empty()) {
        RECT empty = R(card.left + S(22), y, cardW - S(44), S(24));
        DrawTextRect(dc, T(L"race", L"no_players"), empty, GetFont(S(10), false, false),
                     C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    } else {
        for (size_t i = 0; i < g.racePlayers.size() && i < 8; ++i) {
            const RacePlayer& p = g.racePlayers[i];
            RECT row = R(card.left + S(22), y, cardW - S(44), S(30));
            if (p.local) RoundFill(dc, row, S(7), C_SURFACE2, C_SURFACE2);
            RECT dot = R(row.left + S(8), row.top + S(9), S(12), S(12));
            RoundFill(dc, dot, S(6), p.local ? C_ACCENT : C_LINE,
                      p.local ? C_ACCENT : C_LINE);
            WString label = p.name;
            if (p.local) label += L"  " + T(L"race", L"you");
            DrawTextRect(dc, label,
                         R(row.left + S(30), row.top, row.right - row.left - S(40), S(30)),
                         GetFont(S(12), false, false), p.local ? C_ACCENT_DARK : C_INK,
                         DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            y += S(34);
        }
    }

    RECT count = R(card.left + S(22), card.bottom - S(52), cardW - S(44), S(18));
    DrawTextRect(dc, TF(L"race", L"player_count",
                        Args2(IntToString((int)g.racePlayers.size()), L"8")),
                 count, GetFont(S(9), false, false), C_MUTED,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT right = R(margin + cardW + S(20), S(166),
                   g.width - margin * 2 - cardW - S(20), S(360));
    RoundFill(dc, right, S(16), C_SURFACE2, C_LINE);
    RECT tip = R(right.left + S(22), right.top + S(24), right.right - S(44), S(80));
    DrawTextRect(dc, T(L"race", L"lobby_tip"), tip, GetFont(S(12), false, false),
                 C_SOFT, DT_LEFT | DT_TOP | DT_WORDBREAK);
    RECT status = R(right.left + S(22), right.top + S(120), right.right - S(44), S(40));
    DrawTextRect(dc, RaceStatusText(), status, GetFont(S(10), false, false),
                 g.raceStatus == L"error" || g.raceStatus == L"closed" ? C_RED : C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);

    if (g.raceHostFlag) {
        RECT start = R(right.left + S(22), right.bottom - S(78), S(190), S(42));
        DrawButton(dc, start, A_RACE_START, T(L"race", L"start"), BTN_PRIMARY,
                   g.racePlayers.size() >= 2, 13);
    } else {
        RECT wait = R(right.left + S(22), right.bottom - S(62), right.right - S(44), S(20));
        DrawTextRect(dc, T(L"race", L"wait_host"), wait, GetFont(S(11), false, false),
                     C_GOLD, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    DrawFooter(dc, false);
}

static void DrawRacePlay(HDC dc) {
    DrawHeader(dc, true);
    RECT title = R(S(48), S(82), S(520), S(34));
    DrawTextRect(dc, T(L"race", L"play_title"), title, GetFont(S(24), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT sub = R(S(48), S(116), S(620), S(18));
    DrawTextRect(dc, T(L"race", L"play_sub"), sub, GetFont(S(10), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    DrawRaceStats(dc, S(144));

    int margin = S(48);
    int progressW = S(244);
    int panelW = g.width - margin * 2 - progressW - S(16);
    RECT panel = R(margin, S(202), panelW, S(292));
    DrawRaceTextPanel(dc, panel);
    RECT list = R(g.width - margin - progressW, S(202), progressW, S(360));
    DrawRaceProgressList(dc, list);

    WString foot = T(L"race", L"hint");
    RECT fr = R(S(40), g.height - S(64), g.width - S(80), S(20));
    DrawTextRect(dc, foot, fr, GetFont(S(10), false, false), C_MUTED,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    if (GetTickCount() < g.raceStartAt) {
        // 倒计时由文本面板覆盖，底部保留键盘输入提示。
    }
    DrawFooter(dc, false);
}

static void DrawRaceResult(HDC dc) {
    DrawHeader(dc, true);
    RECT title = R(S(48), S(86), S(520), S(40));
    DrawTextRect(dc, T(L"race", L"result_title"), title, GetFont(S(30), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int margin = S(48);
    int cardW = S(660);
    RECT card = R(margin, S(150), cardW, S(470));
    RoundFill(dc, card, S(16), C_SURFACE, C_LINE);

    WString winnerName;
    for (size_t i = 0; i < g.racePlayers.size(); ++i) {
        if (g.racePlayers[i].id == g.raceWinnerId) {
            winnerName = g.racePlayers[i].name;
            break;
        }
    }
    RECT banner = R(card.left + S(24), card.top + S(20), cardW - S(48), S(52));
    RoundFill(dc, banner, S(10), C_ACCENT_SOFT, C_ACCENT_SOFT);
    WString winText = winnerName.empty() ? T(L"race", L"wait_result")
                     : TF(L"race", L"winner", std::vector<WString>(1, winnerName));
    DrawTextRect(dc, winText, banner, GetFont(S(18), true, false), C_ACCENT_DARK,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    std::vector<RacePlayer> sorted = g.racePlayers;
    std::sort(sorted.begin(), sorted.end(), RacePlayerLess);

    int y = card.top + S(90);
    for (size_t i = 0; i < sorted.size() && i < 8; ++i) {
        const RacePlayer& p = sorted[i];
        RECT row = R(card.left + S(24), y, cardW - S(48), S(32));
        if (p.local) RoundFill(dc, row, S(7), C_SURFACE2, C_SURFACE2);
        DrawTextRect(dc, IntToString((int)i + 1),
                     R(row.left + S(8), row.top, S(24), S(32)),
                     GetFont(S(12), true, true), p.finished ? C_ACCENT : C_MUTED,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        WString name = p.name;
        if (p.local) name += L"  " + T(L"race", L"you");
        DrawTextRect(dc, name, R(row.left + S(38), row.top, S(240), S(32)),
                     GetFont(S(11), false, false), p.local ? C_ACCENT_DARK : C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        WString status = p.finished ? T(L"race", L"finished")
                         : TF(L"race", L"progress", Args2(IntToString(p.progress),
                                                          IntToString((int)g.raceText.size())));
        DrawTextRect(dc, status, R(row.left + S(292), row.top, S(150), S(32)),
                     GetFont(S(9), false, true), C_MUTED,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextRect(dc, IntToString(p.wpm) + L" WPM",
                     R(row.right - S(110), row.top, S(100), S(32)),
                     GetFont(S(10), false, true), C_SOFT,
                     DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        y += S(36);
    }

    RECT back = R(card.left + S(24), card.bottom - S(64), S(180), S(40));
    DrawButton(dc, back, A_RACE_MENU, T(L"race", L"back_menu"), BTN_PRIMARY, true, 12);
    RECT home = R(card.left + S(220), card.bottom - S(64), S(180), S(40));
    DrawButton(dc, home, A_NAV_HOME, T(L"race", L"back_home"), BTN_SECONDARY, true, 12);

    DrawFooter(dc, false);
}

static void DrawSettings(HDC dc) {
    DrawHeader(dc, true);

    RECT title = R(S(48), S(86), S(400), S(40));
    DrawTextRect(dc, T(L"settings", L"title"), title, GetFont(S(30), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int cardW = S(720);
    if (cardW > g.width - S(96)) cardW = g.width - S(96);
    RECT card = R((g.width - cardW) / 2, S(142), cardW, S(440));
    RoundFill(dc, card, S(18), C_SURFACE, C_LINE);

    struct Row { int id; const wchar_t* label; const wchar_t* note; bool on; };
    Row rows[2];
    rows[0].id = A_SET_KEYBOARD;
    rows[0].label = L"keyboard";
    rows[0].note = L"keyboard_note";
    rows[0].on = g.showKeyboard;
    rows[1].id = A_SET_HINTS;
    rows[1].label = L"hints";
    rows[1].note = L"hints_note";
    rows[1].on = g.showHints;

    for (int i = 0; i < 2; ++i) {
        int y = card.top + S(24) + i * S(82);
        RECT row = R(card.left + S(24), y, cardW - S(48), S(70));
        DrawTextRect(dc, T(L"settings", rows[i].label),
                     R(row.left + S(8), row.top + S(8), S(400), S(24)),
                     GetFont(S(15), true, false), C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextRect(dc, T(L"settings", rows[i].note),
                     R(row.left + S(8), row.top + S(34), S(480), S(22)),
                     GetFont(S(11), false, false), C_MUTED,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawToggle(dc, R(row.right - S(58), row.top + S(23), S(44), S(24)), rows[i].on);
        AddHotspot(row, rows[i].id);
        if (i == 0) DrawLine(dc, row.left, row.bottom + S(4), row.right, row.bottom + S(4), C_LINE);
    }

    int ry = card.top + S(196);
    RECT resetRow = R(card.left + S(24), ry, cardW - S(48), S(74));
    DrawTextRect(dc, T(L"settings", L"reset"),
                 R(resetRow.left + S(8), resetRow.top + S(8), S(380), S(24)),
                 GetFont(S(15), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawTextRect(dc, T(L"settings", L"reset_note"),
                 R(resetRow.left + S(8), resetRow.top + S(34), S(420), S(22)),
                 GetFont(S(11), false, false), C_MUTED,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    WString resetLabel = g.resetArmed ? T(L"settings", L"reset_confirm")
                                      : T(L"settings", L"reset");
    DrawButton(dc, R(resetRow.right - S(168), resetRow.top + S(18), S(160), S(36)),
               A_SET_RESET, resetLabel, BTN_DANGER, true, 12);
    DrawLine(dc, resetRow.left, resetRow.bottom + S(4), resetRow.right,
             resetRow.bottom + S(4), C_LINE);

    RECT at = R(card.left + S(32), ry + S(92), cardW - S(64), S(24));
    DrawTextRect(dc, T(L"settings", L"about"), at, GetFont(S(13), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    std::vector<WString> a;
    a.push_back(KEYZEN_VERSION);
    RECT ab = R(card.left + S(32), ry + S(118), cardW - S(64), S(50));
    DrawTextRect(dc, TF(L"settings", L"about_text", a), ab,
                 GetFont(S(11), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);
    RECT li = R(card.left + S(32), card.bottom - S(42), cardW - S(64), S(24));
    DrawTextRect(dc, T(L"settings", L"license_text"), li,
                 GetFont(S(9), false, false), C_MUTED,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    DrawFooter(dc, false);
}

static void DrawHelp(HDC dc) {
    DrawHeader(dc, true);

    RECT title = R(S(48), S(86), S(400), S(40));
    DrawTextRect(dc, T(L"help", L"title"), title, GetFont(S(30), true, false),
                 C_INK, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int margin = S(48);
    int gap = S(16);
    int cardW = (g.width - margin * 2 - gap * 2) / 3;
    int top = S(146);
    int cardH = g.height - top - S(60);
    RECT c1 = R(margin, top, cardW, cardH);
    RECT c2 = R(margin + cardW + gap, top, cardW, cardH);
    RECT c3 = R(margin + (cardW + gap) * 2, top, cardW, cardH);

    RoundFill(dc, c1, S(14), C_SURFACE, C_LINE);
    RoundFill(dc, c2, S(14), C_SURFACE, C_LINE);
    RoundFill(dc, c3, S(14), C_SURFACE, C_LINE);

    // 左：规则
    int pad = S(20);
    DrawTextRect(dc, T(L"help", L"intro"),
                 R(c1.left + pad, c1.top + pad, cardW - pad * 2, S(70)),
                 GetFont(S(11), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);
    DrawTextRect(dc, T(L"help", L"rules_title"),
                 R(c1.left + pad, c1.top + S(104), cardW - pad * 2, S(24)),
                 GetFont(S(14), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    for (int i = 1; i <= 4; ++i) {
        WString key = L"rule." + IntToString(i);
        DrawTextRect(dc, T(L"help", key),
                     R(c1.left + pad, c1.top + S(136) + (i - 1) * S(34),
                       cardW - pad * 2, S(28)),
                     GetFont(S(11), false, false), C_SOFT,
                     DT_LEFT | DT_TOP | DT_WORDBREAK);
    }
    DrawTextRect(dc, T(L"help", L"ime_title"),
                 R(c1.left + pad, c1.top + S(296), cardW - pad * 2, S(24)),
                 GetFont(S(13), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawTextRect(dc, T(L"help", L"ime_note"),
                 R(c1.left + pad, c1.top + S(324), cardW - pad * 2, S(90)),
                 GetFont(S(11), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);

    // 中：手指分工
    DrawTextRect(dc, T(L"help", L"fingers_title"),
                 R(c2.left + pad, c2.top + pad, cardW - pad * 2, S(26)),
                 GetFont(S(14), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    const wchar_t* fids[9] = { L"lp", L"lr", L"lm", L"li", L"ri",
                               L"rm", L"rr", L"rp", L"thumb" };
    for (int i = 0; i < 9; ++i) {
        int y = c2.top + S(58) + i * S(34);
        WString fname = T(L"help", WString(L"finger.") + fids[i]);
        WString ex = T(L"help", WString(L"example.") + fids[i]);
        COLORREF fc = FingerColor(ex.empty() ? L' ' : ex[0]);
        HBRUSH b = CreateSolidBrush(fc);
        HGDIOBJ old = SelectObject(dc, b);
        Ellipse(dc, c2.left + pad, y + S(4), c2.left + pad + S(10), y + S(14));
        SelectObject(dc, old);
        DeleteObject(b);
        DrawTextRect(dc, fname, R(c2.left + pad + S(18), y, S(130), S(22)),
                     GetFont(S(11), true, false), C_INK,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextRect(dc, ex, R(c2.left + pad + S(150), y, cardW - pad * 2 - S(150), S(22)),
                     GetFont(S(10), false, true), C_MUTED,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    // 右：其他说明
    DrawTextRect(dc, T(L"help", L"shift_title"),
                 R(c3.left + pad, c3.top + pad, cardW - pad * 2, S(24)),
                 GetFont(S(13), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawTextRect(dc, T(L"help", L"shift_note"),
                 R(c3.left + pad, c3.top + S(50), cardW - pad * 2, S(72)),
                 GetFont(S(11), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);
    DrawTextRect(dc, T(L"help", L"article_title"),
                 R(c3.left + pad, c3.top + S(136), cardW - pad * 2, S(24)),
                 GetFont(S(13), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawTextRect(dc, T(L"help", L"article_note"),
                 R(c3.left + pad, c3.top + S(164), cardW - pad * 2, S(86)),
                 GetFont(S(11), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);
    DrawTextRect(dc, T(L"help", L"game_title"),
                 R(c3.left + pad, c3.top + S(260), cardW - pad * 2, S(24)),
                 GetFont(S(13), true, false), C_INK,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawTextRect(dc, T(L"help", L"game_note"),
                 R(c3.left + pad, c3.top + S(288), cardW - pad * 2, S(86)),
                 GetFont(S(11), false, false), C_SOFT,
                 DT_LEFT | DT_TOP | DT_WORDBREAK);
    std::vector<WString> a;
    a.push_back(KEYZEN_VERSION);
    RECT ver = R(c3.left + pad, c3.bottom - S(34), cardW - pad * 2, S(20));
    DrawTextRect(dc, TF(L"help", L"version", a), ver, GetFont(S(9), false, false),
                 C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    DrawFooter(dc, false);
}

// ---------------- 动作分发 ----------------
static void OnAction(int id) {
    if (id != A_ARTICLE_KEY) g.apiKeyActive = false;

    if (id == A_BRAND || id == A_NAV_HOME) {
        ShowView(VIEW_HOME);
        return;
    }
    if (id == A_NAV_COURSE) {
        ShowView(VIEW_COURSE);
        return;
    }
    if (id == A_NAV_ARTICLE) {
        ShowView(VIEW_ARTICLE);
        return;
    }
    if (id == A_NAV_GAME) {
        ShowView(VIEW_GAME_MENU);
        return;
    }
    if (id == A_NAV_RACE) {
        ShowView(VIEW_RACE_MENU);
        return;
    }
    if (id == A_NAV_SETTINGS) {
        g.returnView = g.view;
        ShowView(VIEW_SETTINGS);
        return;
    }
    if (id == A_NAV_HELP) {
        g.returnView = g.view;
        ShowView(VIEW_HELP);
        return;
    }
    if (id == A_BACK) {
        if (IsRaceView(g.view)) {
            g.race.Stop();
            g.raceStarted = false;
            g.raceLocalDone = false;
            g.raceWinnerSeen = false;
            g.raceStatus.clear();
            g.raceIpActive = false;
            ShowView(g.view == VIEW_RACE_MENU ? VIEW_HOME : VIEW_RACE_MENU);
            return;
        }
        if (g.view == VIEW_SETTINGS || g.view == VIEW_HELP) ShowView(g.returnView);
        else if (g.view == VIEW_RESULT) {
            ShowView(g.resMode == 1 ? VIEW_ARTICLE : VIEW_COURSE);
        } else if (g.view == VIEW_COURSE || g.view == VIEW_ARTICLE ||
                   g.view == VIEW_GAME_MENU) {
            ShowView(VIEW_HOME);
        } else {
            ShowView(VIEW_HOME);
        }
        return;
    }
    if (id == A_CONTINUE) {
        StartLesson(NextLessonIndex());
        return;
    }
    if (id == A_HOME_ARTICLE) {
        ShowView(VIEW_ARTICLE);
        return;
    }
    if (id == A_HOME_GAME) {
        ShowView(VIEW_GAME_MENU);
        return;
    }
    if (id >= A_LESSON_BASE && id < A_LESSON_BASE + 100) {
        StartLesson(id - A_LESSON_BASE);
        return;
    }
    if (id == A_TYPING_BACK) {
        ShowView(g.typingMode == 1 ? VIEW_ARTICLE : VIEW_COURSE);
        return;
    }
    if (id == A_TYPING_RESTART) {
        if (g.typingMode == 1) StartArticle();
        else StartLesson(g.currentLesson);
        return;
    }
    if (id == A_RESULT_RETRY) {
        if (g.resMode == 0) StartLesson(g.currentLesson);
        else StartArticle();
        return;
    }
    if (id == A_RESULT_NEXT) {
        StartLesson(g.currentLesson + 1);
        return;
    }
    if (id == A_RESULT_HOME) {
        ShowView(VIEW_HOME);
        return;
    }
    if (id == A_RESULT_NEW_ARTICLE) {
        ShowView(VIEW_ARTICLE);
        return;
    }
    if (id == A_ARTICLE_TXT) {
        ImportArticleFile(false);
        return;
    }
    if (id == A_ARTICLE_EPUB) {
        ImportArticleFile(true);
        return;
    }
    if (id == A_ARTICLE_CLIP) {
        WString text = ReadClipboardText();
        if (Trim(text).empty()) SetArticleStatus(T(L"article", L"empty_article"), true);
        else SetArticle(text, T(L"article", L"clipboard"));
        InvalidateAll();
        return;
    }
    if (id == A_ARTICLE_SAMPLE) {
        SetArticle(g.texts.Get(L"article.sample", L"zh"),
                   T(L"article", L"sample_title"));
        return;
    }
    if (id == A_ARTICLE_START) {
        StartArticle();
        return;
    }
    if (id == A_ARTICLE_KEY) {
        g.apiKeyActive = true;
        SetFocus(g.hwnd);
        InvalidateAll();
        return;
    }
    if (id >= A_API_TOPIC_BASE && id < A_API_TOPIC_BASE + 20) {
        g.apiTopic = id - A_API_TOPIC_BASE;
        g.apiStatus.clear();
        g.apiStatusError = false;
        InvalidateAll();
        return;
    }
    if (id == A_API_LANG_ZH) {
        g.apiLang = 0;
        g.apiStatus.clear();
        InvalidateAll();
        return;
    }
    if (id == A_API_LANG_EN) {
        g.apiLang = 1;
        g.apiStatus.clear();
        InvalidateAll();
        return;
    }
    if (id == A_ARTICLE_GENERATE) {
        if (g.apiBusy) return;
        if (!IsApiSupported()) {
            g.apiStatus = T(L"article", L"xp_api");
            g.apiStatusError = true;
            InvalidateAll();
            return;
        }
        if (Trim(g.apiKey).empty()) {
            g.apiStatus = T(L"article", L"api_key");
            g.apiStatusError = true;
            g.apiKeyActive = true;
            InvalidateAll();
            return;
        }
        if (g.topics.empty()) return;
        g.apiBusy = true;
        g.apiStatus = T(L"article", L"api_busy");
        g.apiStatusError = false;
        ++g.apiRequestId;
        WString topic = g.topics[g.apiTopic];
        WString prompt = BuildApiPrompt(g.texts, topic, g.apiLang == 0 ? L"zh" : L"en");
        StartDeepSeekRequest(g.hwnd, g.apiRequestId, g.apiKey, prompt);
        InvalidateAll();
        return;
    }
    if (id == A_GAME_MODE_EN) {
        g.gameMode = 0;
        InvalidateAll();
        return;
    }
    if (id == A_GAME_MODE_PY) {
        g.gameMode = 1;
        InvalidateAll();
        return;
    }
    if (id >= A_GAME_DIFF_BASE && id < A_GAME_DIFF_BASE + 3) {
        g.gameDifficulty = id - A_GAME_DIFF_BASE;
        InvalidateAll();
        return;
    }
    if (id == A_GAME_START) {
        StartGame();
        return;
    }
    if (id == A_GAME_RESTART) {
        StartGame();
        return;
    }
    if (id == A_GAME_MENU) {
        ShowView(VIEW_GAME_MENU);
        return;
    }
    if (id == A_SET_KEYBOARD) {
        g.showKeyboard = !g.showKeyboard;
        SaveProgress();
        InvalidateAll();
        return;
    }
    if (id == A_SET_HINTS) {
        g.showHints = !g.showHints;
        SaveProgress();
        InvalidateAll();
        return;
    }
    if (id == A_SET_RESET) {
        if (!g.resetArmed) {
            g.resetArmed = true;
            g.resetArmUntil = GetTickCount() + 4000;
        } else {
            memset(g.passed, 0, sizeof(g.passed));
            memset(g.bestWpm, 0, sizeof(g.bestWpm));
            g.resetArmed = false;
            SaveProgress();
        }
        InvalidateAll();
        return;
    }
    if (id == A_RACE_IP) {
        g.raceIpActive = true;
        SetFocus(g.hwnd);
        InvalidateAll();
        return;
    }
    if (id == A_RACE_HOST) {
        g.race.Stop();
        g.raceIpActive = false;
        g.raceLocalIp = RaceNet::LocalIPv4();
        WString err;
        if (g.race.StartHost(47821, g.raceName, err)) {
            g.raceStatus = L"listening";
            g.raceStarted = false;
            g.raceLocalDone = false;
            g.raceWinnerSeen = false;
            ShowView(VIEW_RACE_LOBBY);
        } else {
            g.raceStatus = L"error";
            InvalidateAll();
        }
        return;
    }
    if (id == A_RACE_JOIN) {
        g.race.Stop();
        g.raceIpActive = false;
        WString err;
        if (Trim(g.raceIp).empty()) {
            g.raceStatus = L"error";
            InvalidateAll();
            return;
        }
        if (g.race.StartClient(g.raceIp, 47821, g.raceName, err)) {
            g.raceStatus = L"connecting";
            g.raceStarted = false;
            g.raceLocalDone = false;
            g.raceWinnerSeen = false;
            ShowView(VIEW_RACE_LOBBY);
        } else {
            g.raceStatus = L"error";
            InvalidateAll();
        }
        return;
    }
    if (id == A_RACE_START) {
        if (!g.raceHostFlag || g.racePlayers.size() < 2) {
            InvalidateAll();
            return;
        }
        WString text = RaceSampleText();
        if (g.race.StartRace(text)) BeginRace(text);
        return;
    }
    if (id == A_RACE_MENU) {
        g.race.Stop();
        g.raceStarted = false;
        g.raceLocalDone = false;
        g.raceWinnerSeen = false;
        g.raceStatus.clear();
        g.raceIpActive = false;
        ShowView(VIEW_RACE_MENU);
        return;
    }
}

// ---------------- 绘制入口 ----------------
static void DrawFrame(HDC dc) {
    g_hotspots.clear();
    Fill(dc, R(0, 0, g.width, g.height), C_BG);
    switch (g.view) {
        case VIEW_HOME: DrawHome(dc); break;
        case VIEW_COURSE: DrawCourse(dc); break;
        case VIEW_TYPING: DrawTyping(dc); break;
        case VIEW_RESULT: DrawResult(dc); break;
        case VIEW_ARTICLE: DrawArticle(dc); break;
        case VIEW_GAME_MENU: DrawGameMenu(dc); break;
        case VIEW_GAME_PLAY: DrawGamePlay(dc); break;
        case VIEW_GAME_OVER: DrawGameOver(dc); break;
        case VIEW_RACE_MENU: DrawRaceMenu(dc); break;
        case VIEW_RACE_LOBBY: DrawRaceLobby(dc); break;
        case VIEW_RACE_PLAY: DrawRacePlay(dc); break;
        case VIEW_RACE_RESULT: DrawRaceResult(dc); break;
        case VIEW_SETTINGS: DrawSettings(dc); break;
        case VIEW_HELP: DrawHelp(dc); break;
        default: break;
    }
}

// ---------------- 消息处理 ----------------
static bool g_keyRepeat = false;

static bool IsHomeMenuId(int id) {
    return id == A_NAV_COURSE || id == A_NAV_ARTICLE || id == A_NAV_GAME ||
           id == A_NAV_RACE || id == A_NAV_SETTINGS || id == A_NAV_HELP;
}

static void PasteApiKey() {
    WString text = ReadClipboardText();
    for (size_t i = 0; i < text.size(); ++i) {
        wchar_t ch = text[i];
        if (ch >= 32 && ch <= 126 && g.apiKey.size() < 200) g.apiKey += ch;
    }
}

static void HandleRaceChar(wchar_t ch) {
    if (g.view != VIEW_RACE_PLAY || !g.raceStarted) return;
    if (g.raceWinnerSeen || g.raceLocalDone) return;
    if (GetTickCount() < g.raceStartAt) return;
    if (ch < 32 || ch > 126) return;

    bool ok = g.raceTyping.Type(ch);
    DWORD now = GetTickCount();
    if (!ok) {
        g.flashUntil = now + 220;
    }
    bool finished = g.raceTyping.Finished();
    if (finished) g.raceLocalDone = true;
    if (finished || !ok || now - g.raceLastSend >= 45) {
        g.raceLastSend = now;
        g.race.SendProgress((int)g.raceTyping.Index(), g.raceTyping.Errors(),
                            g.raceTyping.Wpm(), finished,
                            g.raceTyping.ElapsedMs());
    }
    InvalidateAll();
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mm = (MINMAXINFO*)lParam;
            mm->ptMinTrackSize.x = S(900);
            mm->ptMinTrackSize.y = S(660);
            return 0;
        }
        case WM_SIZE:
            g.width = LOWORD(lParam);
            g.height = HIWORD(lParam);
            EnsureBackBuffer(g.width, g.height);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            EnsureBackBuffer(g.width, g.height);
            if (g_backDC) {
                DrawFrame(g_backDC);
                BitBlt(dc, 0, 0, g.width, g.height, g_backDC, 0, 0, SRCCOPY);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            int hit = HitTest(x, y);
            if (g.view == VIEW_HOME && IsHomeMenuId(hit)) {
                g.homeFocus = hit;
                InvalidateAll();
            }
            if (hit != g.hover) {
                g.hover = hit;
                InvalidateAll();
            }
            TRACKMOUSEEVENT tme;
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            TrackMouseEvent(&tme);
            return 0;
        }
        case WM_MOUSELEAVE:
            if (g.hover != -1) {
                g.hover = -1;
                InvalidateAll();
            }
            return 0;
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hwnd, &pt);
                int hit = HitTest(pt.x, pt.y);
                SetCursor(LoadCursor(NULL, hit != -1 ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        case WM_LBUTTONDOWN: {
            int hit = HitTest(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            g.pressed = hit;
            g.mouseDown = true;
            if (hit != -1) SetCapture(hwnd);
            return 0;
        }
        case WM_LBUTTONUP: {
            int hit = HitTest(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (g.mouseDown && g.pressed == hit && hit != -1) OnAction(hit);
            g.mouseDown = false;
            g.pressed = -1;
            ReleaseCapture();
            InvalidateAll();
            return 0;
        }
        case WM_KEYDOWN: {
            g_keyRepeat = (lParam & 0x40000000) != 0;
            if (wParam == VK_PROCESSKEY) {
                if (g.view == VIEW_TYPING) {
                    g.statusText = T(L"typing", L"ime");
                    g.statusUntil = GetTickCount() + 3500;
                    g.statusError = false;
                    InvalidateAll();
                }
                return 0;
            }
            if (g.view == VIEW_TYPING && !g.capsWarned &&
                (GetKeyState(VK_CAPITAL) & 1)) {
                g.capsWarned = true;
                g.statusText = T(L"typing", L"capslock");
                g.statusUntil = GetTickCount() + 3500;
                g.statusError = false;
                InvalidateAll();
            }
            if (wParam == VK_ESCAPE) {
                if (g.raceIpActive) {
                    g.raceIpActive = false;
                    InvalidateAll();
                    return 0;
                }
                if (g.apiKeyActive) {
                    g.apiKeyActive = false;
                    InvalidateAll();
                    return 0;
                }
                if (IsRaceView(g.view)) {
                    g.race.Stop();
                    g.raceStarted = false;
                    g.raceLocalDone = false;
                    g.raceWinnerSeen = false;
                    g.raceStatus.clear();
                    ShowView(g.view == VIEW_RACE_MENU ? VIEW_HOME : VIEW_RACE_MENU);
                    return 0;
                }
                if (g.view == VIEW_TYPING) {
                    ShowView(g.typingMode == 1 ? VIEW_ARTICLE : VIEW_COURSE);
                } else if (g.view == VIEW_GAME_PLAY) {
                    ShowView(VIEW_GAME_MENU);
                } else if (g.view == VIEW_GAME_OVER) {
                    ShowView(VIEW_GAME_MENU);
                } else if (g.view == VIEW_SETTINGS || g.view == VIEW_HELP) {
                    ShowView(g.returnView);
                } else if (g.view == VIEW_RESULT) {
                    ShowView(g.resMode == 1 ? VIEW_ARTICLE : VIEW_COURSE);
                } else if (g.view == VIEW_COURSE || g.view == VIEW_ARTICLE) {
                    ShowView(VIEW_HOME);
                }
                return 0;
            }
            if (g.view == VIEW_TYPING || g.view == VIEW_GAME_PLAY) {
                if (g_keyRepeat) return 0;
            }
            return 0;
        }
        case WM_CHAR: {
            wchar_t ch = (wchar_t)wParam;
            if (g.apiKeyActive) {
                if (ch == 8) {
                    if (!g.apiKey.empty()) g.apiKey.erase(g.apiKey.size() - 1);
                    InvalidateAll();
                    return 0;
                }
                if (ch == 22) {
                    PasteApiKey();
                    InvalidateAll();
                    return 0;
                }
                if (ch >= 32 && ch <= 126) {
                    if (g.apiKey.size() < 200) g.apiKey += ch;
                    InvalidateAll();
                    return 0;
                }
                return 0;
            }
            if (g.raceIpActive) {
                if (ch == 8) {
                    if (!g.raceIp.empty()) g.raceIp.erase(g.raceIp.size() - 1);
                    InvalidateAll();
                    return 0;
                }
                if (ch == 13) {
                    g.raceIpActive = false;
                    OnAction(A_RACE_JOIN);
                    return 0;
                }
                if ((ch == L'.' || (ch >= L'0' && ch <= L'9')) && g.raceIp.size() < 15) {
                    g.raceIp.push_back(ch);
                    InvalidateAll();
                    return 0;
                }
                return 0;
            }
            if (g_keyRepeat) return 0;
            if (g.view == VIEW_TYPING) {
                HandleTypingChar(ch);
                return 0;
            }
            if (g.view == VIEW_RACE_PLAY) {
                HandleRaceChar(ch);
                return 0;
            }
            if (g.view == VIEW_GAME_PLAY) {
                if (ch >= L'A' && ch <= L'Z') ch = (wchar_t)(ch - L'A' + L'a');
                if (ch >= 32 && ch <= 126) {
                    g.game.TypeChar(ch);
                    g.game.ClearJustMissed();
                    InvalidateAll();
                }
                return 0;
            }
            return 0;
        }
        case WM_TIMER:
            if (wParam == TIMER_CLOCK) {
                if (g.view == VIEW_TYPING && g.typing.Started() &&
                    !g.typing.Finished() && !g.typing.Paused()) {
                    InvalidateAll();
                }
                if (!g.statusText.empty() && GetTickCount() >= g.statusUntil) {
                    g.statusText.clear();
                    InvalidateAll();
                }
                if (g.resetArmed && GetTickCount() >= g.resetArmUntil) {
                    g.resetArmed = false;
                    InvalidateAll();
                }
                if (g.apiKeyActive) InvalidateAll();
            } else if (wParam == TIMER_GAME) {
                if (g.view == VIEW_GAME_PLAY && !g.game.Paused() && !g.game.Over()) {
                    DWORD now = GetTickCount();
                    DWORD delta = now - g.lastGameTick;
                    g.lastGameTick = now;
                    g.game.Update((float)delta / 1000.0f);
                    if (g.game.Over()) {
                        FinishGame();
                    } else {
                        InvalidateAll();
                    }
                }
            } else if (wParam == TIMER_RACE) {
                if (IsRaceView(g.view)) {
                    RefreshRace();
                    InvalidateAll();
                }
            }
            return 0;
        case WM_ACTIVATEAPP:
            g.active = (wParam != 0);
            if (!g.active) {
                if (g.typing.Started() && !g.typing.Finished()) g.typing.Pause();
                if (g.view == VIEW_GAME_PLAY) {
                    g.game.SetPaused(true);
                    g.gameFocusPaused = true;
                }
                InvalidateAll();
            } else {
                g.typing.Resume();
                if (g.view == VIEW_GAME_PLAY && g.gameFocusPaused) {
                    g.game.SetPaused(false);
                    g.gameFocusPaused = false;
                    g.lastGameTick = GetTickCount();
                }
                InvalidateAll();
            }
            return 0;
        case KEYZEN_WM_API_DONE: {
            int id = (int)wParam;
            ApiReply* rep = (ApiReply*)lParam;
            if (!rep) return 0;
            if (id != g.apiRequestId || !g.apiBusy) {
                delete rep;
                return 0;
            }
            g.apiBusy = false;
            if (rep->ok) {
                WString name = T(L"article", L"api_title");
                if (g.apiTopic >= 0 && g.apiTopic < (int)g.topics.size()) {
                    name = g.topics[g.apiTopic];
                }
                SetArticle(rep->text, name);
                g.apiStatus = T(L"article", L"api_ok");
                g.apiStatusError = false;
            } else {
                WString err = rep->error;
                if (err == L"xp") {
                    g.apiStatus = T(L"article", L"xp_api");
                } else if (err == L"key") {
                    g.apiStatus = T(L"error", L"api_key");
                } else if (err == L"json") {
                    g.apiStatus = T(L"article", L"api_empty");
                } else if (StartsWith(err, L"network:")) {
                    std::vector<WString> a;
                    a.push_back(err.substr(8));
                    g.apiStatus = TF(L"error", L"api_network", a);
                } else if (StartsWith(err, L"status:")) {
                    std::vector<WString> a;
                    a.push_back(err.substr(7));
                    g.apiStatus = TF(L"error", L"api_status", a);
                } else {
                    std::vector<WString> a;
                    a.push_back(err);
                    g.apiStatus = TF(L"article", L"api_error", a);
                }
                g.apiStatusError = true;
            }
            delete rep;
            InvalidateAll();
            return 0;
        }
        case WM_CLOSE:
            SaveProgress();
            g.race.Stop();
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            SaveProgress();
            g.race.Stop();
            KillTimer(hwnd, TIMER_CLOCK);
            KillTimer(hwnd, TIMER_GAME);
            KillTimer(hwnd, TIMER_RACE);
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------------- 初始化 ----------------
static WString LocalPlayerName() {
    wchar_t buf[64];
    DWORD size = 64;
    if (GetComputerNameW(buf, &size) && size > 0) return WString(buf, size);
    return L"玩家";
}

static void LoadTopics() {
    g.topics.clear();
    std::vector<std::pair<WString, WString> > raw;
    g.texts.GetSection(L"article.topics", raw);
    for (size_t i = 0; i < raw.size(); ++i) {
        if (!raw[i].second.empty()) g.topics.push_back(raw[i].second);
    }
}

static bool InitApp() {
    WString exe = GetExeDir();
    WString textPath = PathJoin(PathJoin(exe, L"data"), L"texts.ini");
    if (!FileExists(textPath)) textPath = PathJoin(exe, L"texts.ini");
    WString err;
    if (!g.texts.Load(textPath, err)) {
        MessageBoxW(NULL, L"Missing data\\texts.ini", L"Keyzen", MB_ICONERROR);
        return false;
    }
    if (!LoadLessons(g.texts, g.lessons, err)) {
        MessageBoxW(NULL, T(L"error", L"lesson_data").c_str(),
                    T(L"app", L"name").c_str(), MB_ICONERROR);
        return false;
    }
    WString pyPath = PathJoin(PathJoin(exe, L"data"), L"pinyin.dat");
    g.pinyinReady = g.pinyin.Load(pyPath, g.texts, err);
    if (!LoadWordPairs(g.texts, L"game.words.en", g.gameEn)) g.gameEn.clear();
    if (!LoadWordPairs(g.texts, L"game.words.py", g.gamePy)) g.gamePy.clear();
    LoadTopics();

    g.instance = GetModuleHandleW(NULL);
    g.hwnd = NULL;
    g.width = 1024;
    g.height = 720;
    g.scale = 1.0f;
    g.view = VIEW_HOME;
    g.returnView = VIEW_HOME;
    g.hover = -1;
    g.pressed = -1;
    g.mouseDown = false;
    g.active = true;
    g.typingMode = 0;
    g.currentLesson = 0;
    g.articlePage = 0;
    g.articleChinese = 0;
    g.articleSkipped = 0;
    g.articleTruncated = false;
    g.apiTopic = 0;
    g.apiLang = 0;
    g.apiKeyActive = false;
    g.apiBusy = false;
    g.apiRequestId = 0;
    g.resWpm = 0;
    g.resAccuracy = 0;
    g.resErrors = 0;
    g.resTime = 0;
    g.resPassed = false;
    g.resCompleted = false;
    g.resMode = 0;
    g.gameMode = 0;
    g.gameDifficulty = 1;
    g.lastGameTick = 0;
    g.gameFocusPaused = false;
    g.raceName = LocalPlayerName();
    g.raceIp = L"127.0.0.1";
    g.raceLocalIp = RaceNet::LocalIPv4();
    g.raceStatus.clear();
    g.raceText.clear();
    g.racePlayers.clear();
    g.raceStarted = false;
    g.raceLocalDone = false;
    g.raceWinnerSeen = false;
    g.raceIpActive = false;
    g.raceHostFlag = false;
    g.raceWinnerId = -1;
    g.raceStartAt = 0;
    g.raceWinnerAt = 0;
    g.raceLastSend = 0;
    g.homeFocus = A_NAV_COURSE;
    g.resetArmed = false;
    g.resetArmUntil = 0;

    OSVERSIONINFOW vi;
    memset(&vi, 0, sizeof(vi));
    vi.dwOSVersionInfoSize = sizeof(vi);
    GetVersionExW(&vi);
    if (vi.dwMajorVersion >= 6) {
        g_uiFace = L"Microsoft YaHei";
        g_monoFace = L"Consolas";
    } else {
        g_uiFace = L"SimSun";
        g_monoFace = L"Courier New";
    }

    PrepareProgressPath();
    LoadProgress();
    if (g.apiTopic < 0) g.apiTopic = 0;
    if (g.apiTopic >= (int)g.topics.size()) g.apiTopic = 0;
    return true;
}

static void SetDpiAware() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) return;
    typedef BOOL (WINAPI *SetDpiFn)(void);
    SetDpiFn fn = (SetDpiFn)GetProcAddress(user32, "SetProcessDPIAware");
    if (fn) fn();
}

static float DetectScale() {
    HDC dc = GetDC(NULL);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(NULL, dc);
    if (dpi <= 0) dpi = 96;
    return (float)dpi / 96.0f;
}

static int RunSelfTest(const WString& exeDir) {
    WString logPath = PathJoin(exeDir, L"selftest.log");
    FILE* log = _wfopen(logPath.c_str(), L"wb");
    if (!log) return 2;
    int fails = 0;

    #define CHECK(name, cond) do { \
        if (cond) fprintf(log, "PASS %s\n", name); \
        else { fprintf(log, "FAIL %s\n", name); ++fails; } \
        fflush(log); \
    } while (0)

    CHECK("texts-loaded", !g.lessons.empty());
    CHECK("lesson-count", g.lessons.size() == 21);
    CHECK("pinyin-ready", g.pinyinReady);

    bool wordsOk = true;
    bool charsOk = true;
    for (size_t i = 0; i < g.lessons.size(); ++i) {
        const Lesson& l = g.lessons[i];
        for (size_t k = 0; k < l.words.size(); ++k) {
            for (size_t c = 0; c < l.words[k].size(); ++c) {
                wchar_t ch = l.words[k][c];
                if (ch == L' ') continue;
                wchar_t base = (ch >= L'A' && ch <= L'Z') ? (wchar_t)(ch - L'A' + L'a') : ch;
                if (l.keys.find(base) == WString::npos) wordsOk = false;
            }
        }
        for (int n = 0; n < 15; ++n) {
            WString text = GenerateCourseText(l, 1234 + (unsigned int)n + (unsigned int)i * 97);
            if (text.size() < 10) charsOk = false;
            for (size_t c = 0; c < text.size(); ++c) {
                wchar_t ch = text[c];
                if (ch == L' ') continue;
                wchar_t base = (ch >= L'A' && ch <= L'Z') ? (wchar_t)(ch - L'A' + L'a') : ch;
                if (l.keys.find(base) == WString::npos) charsOk = false;
            }
        }
    }
    CHECK("lesson-words-use-known-keys", wordsOk);
    CHECK("generated-text-uses-known-keys", charsOk);

    if (g.pinyinReady) {
        int cn = 0, sk = 0;
        WString py = g.pinyin.Convert(L"你好，世界！", cn, sk, 1000);
        CHECK("pinyin-basic", py == L"ni hao, shi jie!");
        CHECK("pinyin-counts", cn == 4 && sk == 0);
        int cn2 = 0, sk2 = 0;
        WString py2 = g.pinyin.Convert(L"你好！", cn2, sk2, 1000);
        CHECK("pinyin-punctuation", py2 == L"ni hao!");
    }

    TypingSession ts;
    ts.Reset(L"abc");
    bool wrong = ts.Type(L'x');
    CHECK("typing-strict", !wrong && ts.Index() == 0 && ts.Errors() == 1);
    ts.Type(L'a');
    ts.Type(L'b');
    ts.Type(L'c');
    CHECK("typing-finish", ts.Finished() && ts.Index() == 3);
    CHECK("typing-accuracy", ts.Accuracy() == 75);

    std::vector<WString> pages = SplitPages(L"one two three four five six seven eight nine ten", 40);
    bool pageOk = !pages.empty();
    for (size_t i = 0; i < pages.size(); ++i) {
        if (pages[i].size() > 40) pageOk = false;
    }
    CHECK("pages", pageOk);

    std::string json = "{\"choices\":[{\"message\":{\"content\":\"hello\\nworld\"}}]}";
    bool jok = false;
    WString content = ParseDeepSeekContent(json, jok);
    CHECK("json-content", jok && content == L"hello\nworld");

    WString epubPath = PathJoin(PathJoin(exeDir, L"testdata"), L"sample.epub");
    if (FileExists(epubPath)) {
        WString text, e;
        bool ok = LoadEpubFile(epubPath, text, e);
        fprintf(log, "INFO epub ok=%d size=%d err=%s\n", ok ? 1 : 0,
                (int)text.size(), WideToUtf8(e).c_str());
        CHECK("epub-load", ok && text.size() > 50 && text.find(L"你好") != WString::npos);
    }

    {
        fflush(log);
        RaceNet host;
        RaceNet client;
        WString raceError;
        bool hostOk = host.StartHost(47833, L"Host", raceError);
        fflush(log);
        bool clientOk = client.StartClient(L"127.0.0.1", 47833, L"Client", raceError);
        fflush(log);
        Sleep(700);
        fflush(log);
        RaceSnapshot hostState;
        RaceSnapshot clientState;
        host.Snapshot(hostState);
        client.Snapshot(clientState);
        CHECK("race-host", hostOk && hostState.active);
        CHECK("race-join", clientOk && clientState.players.size() >= 2);
        if (hostOk && clientOk) {
            bool started = host.StartRace(
                L"the quick brown fox jumps over the lazy dog");
            fflush(log);
            Sleep(250);
            client.Snapshot(clientState);
            CHECK("race-start", started && clientState.started &&
                                !clientState.text.empty());
            client.SendProgress(5, 0, 30, false, 1000);
            Sleep(250);
            host.Snapshot(hostState);
            bool progressSeen = false;
            for (size_t i = 0; i < hostState.players.size(); ++i) {
                if (hostState.players[i].id != 0 &&
                    hostState.players[i].progress >= 5) progressSeen = true;
            }
            CHECK("race-progress", progressSeen);
        }
        host.Stop();
        client.Stop();
        fflush(log);
    }

    fprintf(log, "RESULT %s (%d failures)\n", fails == 0 ? "PASS" : "FAIL", fails);
    fclose(log);
    #undef CHECK
    return fails == 0 ? 0 : 1;
}

// ---------------- 入口 ----------------
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
    SetDpiAware();
    g.instance = instance;
    if (!InitApp()) return 1;

    WString cmd = GetCommandLineW();
    bool selfTest = cmd.find(L"--selftest") != WString::npos;

    if (selfTest) {
        return RunSelfTest(GetExeDir());
    }

    float baseScale = DetectScale();
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    float workH = (float)(work.bottom - work.top);
    // 高 DPI 或矮屏幕时按可用高度缩一点，避免窗口跑到任务栏下面。
    float fit = workH / (760.0f * baseScale);
    g.scale = baseScale;
    if (fit < 1.0f) {
        g.scale = baseScale * fit;
        if (g.scale < 0.72f) g.scale = 0.72f;
    }
    g.width = S(1024);
    g.height = S(700);
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT frame = R(0, 0, g.width, g.height);
    AdjustWindowRectEx(&frame, style, FALSE, 0);
    int frameW = (frame.right - frame.left) - g.width;
    int frameH = (frame.bottom - frame.top) - g.height;
    int maxW = work.right - work.left - frameW - S(10);
    int maxH = work.bottom - work.top - frameH - S(10);
    if (g.width > maxW) g.width = maxW;
    if (g.height > maxH) g.height = maxH;

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = KEYZEN_APP_CLASS;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    if (!wc.hIcon) wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm = wc.hIcon;
    if (!RegisterClassExW(&wc)) return 1;

    WString title = T(L"app", L"name") + L" " + KEYZEN_VERSION;
    RECT wr;
    wr.left = 0;
    wr.top = 0;
    wr.right = g.width;
    wr.bottom = g.height;
    AdjustWindowRectEx(&wr, style, FALSE, 0);
    int winW = wr.right - wr.left;
    int winH = wr.bottom - wr.top;
    int x = work.left + ((work.right - work.left) - winW) / 2;
    int y = work.top + ((work.bottom - work.top) - winH) / 2;
    if (x < work.left) x = work.left;
    if (y < work.top) y = work.top;

    g.hwnd = CreateWindowExW(0, KEYZEN_APP_CLASS, title.c_str(), style,
                             x, y, winW, winH, NULL, NULL, instance, NULL);
    if (!g.hwnd) return 1;

    ShowWindow(g.hwnd, SW_SHOW);
    UpdateWindow(g.hwnd);
    SetTimer(g.hwnd, TIMER_CLOCK, 100, NULL);

    if (cmd.find(L"--view=typing") != WString::npos) StartLesson(0);
    else if (cmd.find(L"--view=course") != WString::npos) ShowView(VIEW_COURSE);
    else if (cmd.find(L"--view=articlesample") != WString::npos) {
        SetArticle(g.texts.Get(L"article.sample", L"zh"),
                   T(L"article", L"sample_title"));
        ShowView(VIEW_ARTICLE);
    } else if (cmd.find(L"--view=articletype") != WString::npos) {
        SetArticle(g.texts.Get(L"article.sample", L"zh"),
                   T(L"article", L"sample_title"));
        StartArticle();
    } else if (cmd.find(L"--view=article") != WString::npos) ShowView(VIEW_ARTICLE);
    else if (cmd.find(L"--view=gameplay") != WString::npos) { ShowView(VIEW_GAME_MENU); StartGame(); }
    else if (cmd.find(L"--view=game") != WString::npos) ShowView(VIEW_GAME_MENU);
    else if (cmd.find(L"--view=race") != WString::npos) ShowView(VIEW_RACE_MENU);
    else if (cmd.find(L"--view=settings") != WString::npos) ShowView(VIEW_SETTINGS);
    else if (cmd.find(L"--view=help") != WString::npos) ShowView(VIEW_HELP);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_backDC) DeleteDC(g_backDC);
    if (g_backBitmap) DeleteObject(g_backBitmap);
    for (std::map<int, HFONT>::iterator it = g_fonts.begin(); it != g_fonts.end(); ++it) {
        DeleteObject(it->second);
    }
    g_fonts.clear();
    return (int)msg.wParam;
}

