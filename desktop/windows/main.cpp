#define NOMINMAX
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <icmpapi.h>
#include <netioapi.h>
#include <bcrypt.h>
#include <windowsx.h>
#include <objidl.h>
#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <cctype>
#include <thread>
#include <atomic>
#include <string>
#include <shellapi.h>
#include <cwchar>
#include <cwctype>
#include <commdlg.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <functional>
#include <mutex>

#ifdef _MSC_VER
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(linker, "/MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\"")
#endif

using namespace Gdiplus;

static const int W = 520;
static const int H = 720;
static const int TITLE_H = 44;

static const Color K_BG(255, 14, 18, 32);
static const Color K_CARD(255, 26, 32, 51);
static const Color K_INK(255, 238, 240, 246);
static const Color K_MUTED(255, 138, 147, 173);
static const Color K_MINT(255, 94, 230, 181);
static const Color K_AMBER(255, 255, 193, 102);
static const Color K_RED(255, 255, 122, 133);
static const Color K_VIOLET(255, 124, 108, 255);
static const Color K_BLUE(255, 63, 169, 245);
static const Color K_DISC1(255, 229, 86, 109);
static const Color K_DISC2(255, 184, 62, 122);
static const Color K_CROWN(255, 255, 215, 122);
static const Color K_SUB_A1(255, 75, 63, 196);
static const Color K_SUB_A2(255, 31, 111, 178);
static const Color K_SUB_I1(255, 42, 49, 80);
static const Color K_SUB_I2(255, 26, 32, 51);
static const Color K_ICON_CHECK(255, 75, 63, 196);

static const wchar_t* BUY_URL = L"https://funpay.com/users/17807093/";
static const long long PERIOD_SEC = 30LL * 86400LL;
static const ULONG64   GB = 1024ULL * 1024ULL * 1024ULL;

struct Plan { int months; int days; int price; const wchar_t* code; };
static const Plan PLANS[3] = { {1, 30, 179, L"1m"}, {3, 90, 449, L"3m"}, {12, 365, 1520, L"12m"} };
static const int BASE_PRICE = 199;

enum State { ST_OFF, ST_CONNECTING, ST_ON };
enum ScreenState { SCR_LOGIN, SCR_REGISTER, SCR_MAIN, SCR_SUB, SCR_SETTINGS };

enum Hit {
    H_NONE = 0, H_CLOSE, H_MIN, H_CONNECT, H_EDIT_AVATAR, H_SETTINGS, H_SUBCARD,
    H_LOGIN, H_SWITCH, H_FIELD_USER, H_FIELD_PASS, H_BUY, H_BACK,
    H_PLAN0, H_PLAN1, H_PLAN2, H_FIELD_KEY, H_ACTIVATE, H_SNOW, H_LOGOUT, H_STAY, H_COUNT
};

struct Particle { float x, y, r, speed, phase, alpha; };

struct Account {
    std::wstring user, salt, hash, avatar;
    long long    subExpire = 0;
    long long    periodStart = 0;
    ULONG64      traffic = 0;
};

static HWND  g_hWnd = nullptr;
static State g_state = ST_OFF;
static ScreenState g_screen = SCR_LOGIN;

static Account g_acc;
static Bitmap* g_avatarBitmap = nullptr;

static std::wstring g_inputUser, g_inputPass, g_loginError;
static bool  g_inputFocusUser = true;
static int   g_failCount = 0;
static ULONGLONG g_lockUntil = 0;
static std::wstring g_inputKey, g_keyMsg;
static bool g_keyFocus = true, g_keyMsgOk = false;
static float g_keyMsgT = 0.f;
static int g_keyFails = 0;
static ULONGLONG g_keyLock = 0;

static Hit   g_hit = H_NONE, g_down = H_NONE;
static float g_hv[H_COUNT] = {};
static float g_pressAnim[H_COUNT] = {};
static bool  g_tracking = false, g_closing = false;
static bool  g_snowEnabled = true;
static bool  g_confirmLogout = false;
static float g_scroll = 0.f;
static bool  g_dragScroll = false;
static int   g_selPlan = 1;
static float g_planSel[3] = { 0.f, 1.f, 0.f };
static float g_focus[3] = { 1.f, 0.f, 0.f };

static float g_time = 0.f, g_press = 0.f, g_conn = 0.f, g_pingFade = 1.f, g_alpha = 0.f;
static Color g_heroColor(255, 138, 147, 173);
static float g_scrTime = 0.f, g_shake = 0.f, g_keyShake = 0.f, g_periodBar = 0.f;
static float g_priceShown = 0.f, g_trafficShown = 0.f, g_rip = 0.f;
static BYTE  g_lastA = 0;

static ULONGLONG g_connectedAt = 0, g_lastTick = 0, g_lastSample = 0, g_lastSave = 0;
static int  g_ping = -1, g_failStreak = 0;
static std::vector<int> g_pings;
static std::vector<Particle> g_particles;

static ULONG64 g_lastRx = 0, g_lastTx = 0;
static bool    g_haveBase = false;
static float   g_downSpeed = 0.f, g_upSpeed = 0.f;

static ULONG_PTR   g_gdipToken = 0;
static FontFamily* g_ff = nullptr;
static FontFamily* g_ffSemi = nullptr;
static FontFamily* g_ffSym = nullptr;
static std::vector<std::pair<int, Font*>> g_fonts;

static HANDLE g_xrayProc = nullptr;
static HANDLE g_hevProc = nullptr;
static std::wstring g_xrayCfgPath;
static std::wstring g_hevCfgPath;
static int g_socksPort = 10808;

static const wchar_t* TUNNEL_NAME = L"GloamVPN";
static const wchar_t* XRAY_PROC_NAME = L"xray.exe";
static const wchar_t* HEV_PROC_NAME = L"hev-socks5-tunnel.exe";
static const wchar_t* XRAY_CFG = L"vless.json";
static const wchar_t* HEV_CFG = L"hev-socks5.yaml";

static std::atomic<bool> g_busy(false);
static std::atomic<bool> g_pingRun(false);
static std::atomic<int>  g_workers(0);
static std::thread g_pingThread;
static std::wstring g_confPath;
static std::string  g_pingIp = "1.1.1.1";
static const wchar_t* g_errMsg = nullptr;
static ULONGLONG g_errUntil = 0;

static HICON g_icoBig = nullptr, g_icoSmall = nullptr;

#define WM_APP_CONNECTED (WM_APP + 1)
#define WM_APP_PING      (WM_APP + 2)
#define WM_APP_UI        (WM_APP + 3)

static std::wstring ExeDir() {
    wchar_t b[MAX_PATH];
    GetModuleFileNameW(nullptr, b, MAX_PATH);
    std::wstring s = b;
    return s.substr(0, s.find_last_of(L"\\/"));
}

static std::wstring SnowPath() { return ExeDir() + L"\\snow_off.dat"; }
static bool LoadSnow() { return GetFileAttributesW(SnowPath().c_str()) == INVALID_FILE_ATTRIBUTES; }
static void SaveSnow(bool on) {
    if (on) { DeleteFileW(SnowPath().c_str()); return; }
    HANDLE h = CreateFileW(SnowPath().c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) { DWORD w = 0; WriteFile(h, "OFF", 3, &w, nullptr); CloseHandle(h); }
}

static long long NowUnix() { return (long long)time(nullptr); }

static bool IsPremium() { return g_acc.subExpire > NowUnix(); }

static int DaysLeftSub() {
    long long d = g_acc.subExpire - NowUnix();
    return d <= 0 ? 0 : (int)((d + 86399) / 86400);
}

static std::wstring FmtDate(long long t) {
    __time64_t tt = t;
    tm lt = {};
    _localtime64_s(&lt, &tt);
    wchar_t b[32];
    swprintf_s(b, L"%02d.%02d.%04d", lt.tm_mday, lt.tm_mon + 1, lt.tm_year + 1900);
    return b;
}

static void RollPeriod(Account& a) {
    long long now = NowUnix();
    if (a.periodStart == 0) { a.periodStart = now; return; }
    if (now - a.periodStart >= PERIOD_SEC) {
        a.traffic = 0;
        a.periodStart += ((now - a.periodStart) / PERIOD_SEC) * PERIOD_SEC;
    }
}

static std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep) {
    std::vector<std::wstring> out;
    size_t st = 0;
    for (;;) {
        size_t p = s.find(sep, st);
        if (p == std::wstring::npos) { out.push_back(s.substr(st)); break; }
        out.push_back(s.substr(st, p - st));
        st = p + 1;
    }
    return out;
}

static std::wstring ToHex(const BYTE* d, size_t n) {
    static const wchar_t* HX = L"0123456789abcdef";
    std::wstring s;
    for (size_t i = 0; i < n; i++) { s += HX[d[i] >> 4]; s += HX[d[i] & 15]; }
    return s;
}


static std::wstring DataPath(const wchar_t* name) { return ExeDir() + L"\\" + name; }


static const wchar_t* API_HOST = L"45.9.117.198";
static const INTERNET_PORT API_PORT = 8443;
static const char* API_PIN = "81febbdfd68746198029a1633b5d6b45692f5658da439f5d88a4ded34e87db3f";

static std::string g_token;
static std::wstring g_errText;
static bool g_authBusy = false, g_keyBusy = false, g_refreshing = false;

static void ForceLogout(const std::wstring& msg);
static void KeyResult(bool ok, const std::wstring& msg);
static bool IsElevated();
static ULONG GetAdapterIndex(const wchar_t* name);

static void SaveCurrent() {}   

static std::string Utf8(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
static std::wstring FromUtf8(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}
static std::string JEsc(const std::string& s) {
    std::string o;
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += (char)c; }
        else if (c < 32) { char b[8]; sprintf_s(b, "\\u%04x", c); o += b; }
        else o += (char)c;
    }
    return o;
}
static bool JStr(const std::string& j, const char* key, std::string& out) {
    std::string k = std::string("\"") + key + "\"";
    size_t p = j.find(k);
    if (p == std::string::npos) return false;
    p = j.find(':', p + k.size());
    if (p == std::string::npos) return false;
    p = j.find_first_not_of(" \t\r\n", p + 1);
    if (p == std::string::npos || j[p] != '"') return false;
    out.clear();
    for (++p; p < j.size() && j[p] != '"'; ++p) {
        if (j[p] == '\\' && p + 1 < j.size()) {
            ++p;
            out += (j[p] == 'n' ? '\n' : j[p] == 'r' ? '\r' : j[p] == 't' ? '\t' : j[p]);
        } else out += j[p];
    }
    return true;
}
static long long JNum(const std::string& j, const char* key, long long def = 0) {
    std::string k = std::string("\"") + key + "\"";
    size_t p = j.find(k);
    if (p == std::string::npos) return def;
    p = j.find(':', p + k.size());
    if (p == std::string::npos) return def;
    p = j.find_first_not_of(" \t\r\n", p + 1);
    if (p == std::string::npos || !(isdigit((unsigned char)j[p]) || j[p] == '-')) return def;
    return _strtoi64(j.c_str() + p, nullptr, 10);
}

static bool PinOk(HINTERNET req) {
    PCCERT_CONTEXT c = nullptr;
    DWORD sz = sizeof(c);
    if (!WinHttpQueryOption(req, WINHTTP_OPTION_SERVER_CERT_CONTEXT, &c, &sz) || !c) return false;
    BYTE h[32];
    bool ok = BCRYPT_SUCCESS(BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
        c->pbCertEncoded, c->cbCertEncoded, h, 32));
    CertFreeCertificateContext(c);
    if (!ok) return false;
    char b[65];
    for (int i = 0; i < 32; i++) sprintf_s(b + i * 2, 3, "%02x", h[i]);
    return strcmp(b, API_PIN) == 0;
}

struct ApiRes { bool ok = false; int code = 0; std::string body; std::wstring err = L"Нет связи с сервером"; };

static ApiRes ApiCall(const char* method, const wchar_t* path, const std::string& token, const std::string& body) {
    ApiRes r;
    HINTERNET s = WinHttpOpen(L"GloamVPN/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!s) return r;
    WinHttpSetTimeouts(s, 8000, 8000, 15000, 15000);
    HINTERNET c = WinHttpConnect(s, API_HOST, API_PORT, 0);
    DWORD fl = SECURITY_FLAG_IGNORE_UNKNOWN_CA | SECURITY_FLAG_IGNORE_CERT_CN_INVALID |
               SECURITY_FLAG_IGNORE_CERT_DATE_INVALID | SECURITY_FLAG_IGNORE_CERT_WRONG_USAGE;
    auto open = [&](const wchar_t* m, const wchar_t* p) -> HINTERNET {
        HINTERNET q = WinHttpOpenRequest(c, m, p, nullptr, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
        if (q) WinHttpSetOption(q, WINHTTP_OPTION_SECURITY_FLAGS, &fl, sizeof(fl));
        return q;
    };
    if (c) {
        
        HINTERNET pr = open(L"GET", L"/");
        bool pinned = pr && WinHttpSendRequest(pr, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && PinOk(pr);
        if (pr) WinHttpCloseHandle(pr);
        if (pinned) {
            HINTERNET q = open(std::wstring(method, method + strlen(method)).c_str(), path);
            if (q) {
                std::wstring hd = L"Content-Type: application/json\r\n";
                if (!token.empty()) hd += L"Authorization: Bearer " + FromUtf8(token) + L"\r\n";
                DWORD len = (DWORD)body.size();
                if (WinHttpSendRequest(q, hd.c_str(), (DWORD)-1, len ? (LPVOID)body.data() : WINHTTP_NO_REQUEST_DATA, len, len, 0)
                    && PinOk(q) && WinHttpReceiveResponse(q, nullptr)) {
                    DWORD code = 0, cs = sizeof(code);
                    WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &code, &cs, WINHTTP_NO_HEADER_INDEX);
                    DWORD n = 0;
                    char buf[4096];
                    while (WinHttpReadData(q, buf, sizeof(buf), &n) && n) r.body.append(buf, n);
                    r.code = (int)code;
                    r.ok = code >= 200 && code < 300;
                    if (r.ok) r.err.clear();
                    else {
                        std::string d;
                        if (JStr(r.body, "detail", d) && !d.empty()) r.err = FromUtf8(d);
                        else r.err = L"Ошибка сервера (" + std::to_wstring(code) + L")";
                    }
                }
                WinHttpCloseHandle(q);
            }
        }
        WinHttpCloseHandle(c);
    }
    WinHttpCloseHandle(s);
    return r;
}


static void UiPost(std::function<void()> f) {
    PostMessageW(g_hWnd, WM_APP_UI, 0, (LPARAM)new std::function<void()>(std::move(f)));
}

static std::wstring ReadLineFile(const std::wstring& path) {
    FILE* f = nullptr;
    _wfopen_s(&f, path.c_str(), L"rt, ccs=UTF-8");
    if (!f) return L"";
    wchar_t line[1024] = {};
    fgetws(line, 1024, f);
    fclose(f);
    std::wstring s = line;
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r')) s.pop_back();
    return s;
}


static std::wstring AvatarFile(const std::wstring& u) {
    std::string b = Utf8(u);
    for (auto& ch : b) ch = (char)tolower((unsigned char)ch);
    return DataPath((L"avatar_" + ToHex((const BYTE*)b.data(), b.size()) + L".txt").c_str());
}
static void SaveAvatarPath() {
    FILE* f = nullptr;
    _wfopen_s(&f, AvatarFile(g_acc.user).c_str(), L"wt, ccs=UTF-8");
    if (f) { fputws(g_acc.avatar.c_str(), f); fclose(f); }
}


static std::string DeviceId() {
    std::wstring p = DataPath(L"device.dat");
    std::wstring s = ReadLineFile(p);
    if (!s.empty()) return Utf8(s);
    BYTE r[6] = {};
    BCryptGenRandom(nullptr, r, 6, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    std::wstring id = L"win-" + ToHex(r, 6);
    FILE* f = nullptr;
    _wfopen_s(&f, p.c_str(), L"wt, ccs=UTF-8");
    if (f) { fputws(id.c_str(), f); fclose(f); }
    return Utf8(id);
}

static std::wstring ReadSession() {
    FILE* f = nullptr;
    _wfopen_s(&f, DataPath(L"session.dat").c_str(), L"rt, ccs=UTF-8");
    if (!f) return L"";
    wchar_t line[256] = {};
    fgetws(line, 256, f);
    fclose(f);
    std::wstring s = line;
    while (!s.empty() && (s.back() == L'\n' || s.back() == L'\r')) s.pop_back();
    return s;
}

static void WriteSession(const std::wstring& user) {
    std::wstring path = DataPath(L"session.dat");
    if (user.empty()) { DeleteFileW(path.c_str()); return; }
    FILE* f = nullptr;
    _wfopen_s(&f, path.c_str(), L"wt, ccs=UTF-8");
    if (f) { fputws(user.c_str(), f); fclose(f); }
}

static void LoadAvatar(const std::wstring& path) {
    delete g_avatarBitmap;
    g_avatarBitmap = nullptr;
    if (path.empty()) return;

    Bitmap src(path.c_str());
    if (src.GetLastStatus() != Ok || src.GetWidth() == 0 || src.GetHeight() == 0) return;

    const int S = 160;
    Bitmap* out = new Bitmap(S, S, PixelFormat32bppARGB);
    {
        Graphics gg(out);
        gg.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        gg.SetSmoothingMode(SmoothingModeHighQuality);
        gg.SetPixelOffsetMode(PixelOffsetModeHalf);
        float w = (float)src.GetWidth(), h = (float)src.GetHeight();
        float s = std::min(w, h);
        gg.DrawImage(&src, RectF(0.f, 0.f, (REAL)S, (REAL)S), (w - s) / 2.f, (h - s) / 2.f, s, s, UnitPixel);
    }
    if (out->GetLastStatus() != Ok) { delete out; return; }
    g_avatarBitmap = out;
}

static void SelectAvatar() {
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    wchar_t szFile[MAX_PATH] = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Изображения\0*.png;*.jpg;*.jpeg;*.bmp\0Все файлы\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn) == TRUE) {
        g_acc.avatar = szFile;
        LoadAvatar(g_acc.avatar);
        SaveAvatarPath();
    }
}

static float Clamp01(float t) { return t < 0.f ? 0.f : (t > 1.f ? 1.f : t); }
static float Ease(float t) { t = Clamp01(t); float u = 1.f - t; return 1.f - u * u * u; }

static float PeriodFrac() {
    if (g_acc.periodStart == 0) return 0.f;
    return Clamp01((float)((double)(NowUnix() - g_acc.periodStart) / (double)PERIOD_SEC));
}

static Color LerpC(Color a, Color b, float t) {
    t = Clamp01(t);
    return Color((BYTE)(a.GetA() + (b.GetA() - a.GetA()) * t),
        (BYTE)(a.GetR() + (b.GetR() - a.GetR()) * t),
        (BYTE)(a.GetG() + (b.GetG() - a.GetG()) * t),
        (BYTE)(a.GetB() + (b.GetB() - a.GetB()) * t));
}

static Color WithA(Color c, float a) {
    return Color((BYTE)(Clamp01(a) * 255.f), c.GetR(), c.GetG(), c.GetB());
}

static void Approach(float& v, float target, float rate, float dt) {
    v += (target - v) * std::min(1.f, dt * rate);
}

static void RoundRectPath(GraphicsPath& p, float x, float y, float w, float h, float r) {
    float d = r * 2.f;
    if (d > h) d = h;
    if (d > w) d = w;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}

static void Txt(Graphics& g, const WCHAR* s, Font* f, RectF r, Color c,
    StringAlignment h = StringAlignmentCenter,
    StringAlignment v = StringAlignmentCenter) {
    StringFormat sf;
    sf.SetAlignment(h);
    sf.SetLineAlignment(v);
    sf.SetFormatFlags(StringFormatFlagsNoWrap);
    SolidBrush b(c);
    g.DrawString(s, -1, f, r, &sf, &b);
}

static void TxtEll(Graphics& g, const WCHAR* s, Font* f, RectF r, Color c,
    StringAlignment h = StringAlignmentNear) {
    StringFormat sf;
    sf.SetAlignment(h);
    sf.SetLineAlignment(StringAlignmentCenter);
    sf.SetTrimming(StringTrimmingEllipsisCharacter);
    sf.SetFormatFlags(StringFormatFlagsNoWrap);
    SolidBrush b(c);
    g.DrawString(s, -1, f, r, &sf, &b);
}

static float TextW(Graphics& g, const std::wstring& s, Font* f) {
    if (s.empty()) return 0.f;
    RectF b;
    g.MeasureString(s.c_str(), -1, f, PointF(0.f, 0.f), StringFormat::GenericTypographic(), &b);
    return b.Width;
}

static void Card(Graphics& g, float x, float y, float w, float h, float r,
    Color c1, Color c2, Color border, float bw = 1.f) {
    GraphicsPath p;
    RoundRectPath(p, x, y, w, h, r);
    LinearGradientBrush b(RectF(x, y, w, h), c1, c2, LinearGradientModeVertical);
    g.FillPath(&b, &p);
    Pen pen(border, bw);
    g.DrawPath(&pen, &p);
}

static void Glow(Graphics& g, float x, float y, float w, float h, float r, Color c, float k, int layers = 3) {
    if (k <= 0.01f) return;
    for (int i = layers; i >= 1; i--) {
        GraphicsPath gp;
        RoundRectPath(gp, x, y, w, h, r);
        Pen pn(WithA(c, k * 0.12f / (float)i * 2.f), 2.f + i * 3.f);
        g.DrawPath(&pn, &gp);
    }
}

static void DrawAvatar(Graphics& g, float cx, float cy, float r) {
    if (!g_avatarBitmap) return;
    GraphicsPath disc;
    disc.AddEllipse(cx - r, cy - r, r * 2.f, r * 2.f);
    g.SetClip(&disc);
    g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
    g.DrawImage(g_avatarBitmap, RectF(cx - r, cy - r, r * 2.f, r * 2.f));
    g.ResetClip();
}

static Font* GetFont(float size, bool bold = false, bool sym = false) {
    FontFamily* fam = g_ff;
    int style = bold ? FontStyleBold : FontStyleRegular;
    if (sym && g_ffSym) {
        fam = g_ffSym;
        style = FontStyleRegular;
    } else if (bold && g_ffSemi) {
        fam = g_ffSemi;
        style = FontStyleRegular;
    }
    int key = (int)(size * 10.f) | (bold ? 1 << 16 : 0) | (sym ? 1 << 17 : 0);
    for (auto& kv : g_fonts) if (kv.first == key) return kv.second;
    Font* f = new Font(fam, size, style, UnitPixel);
    g_fonts.push_back({ key, f });
    return f;
}

static void DrawLogo(Graphics& g, float x, float y, float sz) {
    float s = sz / 108.f;
    GraphicsPath lp;
    RoundRectPath(lp, x, y, sz, sz, sz * 0.23f);
    LinearGradientBrush lb(RectF(x, y, sz, sz), K_VIOLET, K_BLUE, LinearGradientModeForwardDiagonal);
    g.FillPath(&lb, &lp);

    GraphicsPath sh;
    sh.AddLine(x + 54.f * s, y + 27.f * s, x + 77.f * s, y + 35.f * s);
    sh.AddLine(x + 77.f * s, y + 35.f * s, x + 77.f * s, y + 53.f * s);
    sh.AddBezier(PointF(x + 77.f * s, y + 53.f * s), PointF(x + 77.f * s, y + 68.f * s),
        PointF(x + 68.f * s, y + 76.f * s), PointF(x + 54.f * s, y + 82.f * s));
    sh.AddBezier(PointF(x + 54.f * s, y + 82.f * s), PointF(x + 40.f * s, y + 76.f * s),
        PointF(x + 31.f * s, y + 68.f * s), PointF(x + 31.f * s, y + 53.f * s));
    sh.AddLine(x + 31.f * s, y + 53.f * s, x + 31.f * s, y + 35.f * s);
    sh.CloseFigure();
    SolidBrush wb(Color(255, 255, 255, 255));
    g.FillPath(&wb, &sh);

    Pen cp(K_ICON_CHECK, std::max(1.f, 6.f * s));
    cp.SetStartCap(LineCapRound);
    cp.SetEndCap(LineCapRound);
    cp.SetLineJoin(LineJoinRound);
    PointF pts[3] = { PointF(x + 43.f * s, y + 53.f * s), PointF(x + 51.f * s, y + 61.f * s), PointF(x + 66.f * s, y + 46.f * s) };
    g.DrawLines(&cp, pts, 3);
}

static HICON MakeIcon(int size) {
    Bitmap bmp(size, size, PixelFormat32bppARGB);
    {
        Graphics g(&bmp);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAlias);
        g.Clear(Color(0, 0, 0, 0));
        DrawLogo(g, 0.f, 0.f, (float)size);
    }
    HICON h = nullptr;
    bmp.GetHICON(&h);
    return h;
}

static RECT CloseRect() { return { W - 50, 8, W - 14, 36 }; }
static RECT MinRect() { return { W - 92, 8, W - 56, 36 }; }

static bool In(const RECT& r, POINT p) { return PtInRect(&r, p) != 0; }

static float LineH(float sz) { return floorf(sz * 1.34f + 0.5f); }

static bool InRf(const RectF& r, const POINT& p) {
    return p.x >= r.X && p.x < r.X + r.Width && p.y >= r.Y && p.y < r.Y + r.Height;
}

static std::wstring KeyDisplay(const std::wstring& raw) {
    std::wstring out;
    for (size_t i = 0; i < raw.size(); i++) {
        if (i > 0 && i % 5 == 0) out += L'-';
        out += raw[i];
    }
    return out;
}

static float SubRowH(bool active, bool clickable) {
    float h = std::max(44.f, LineH(19.f) + LineH(13.f));
    if (active) h = std::max(h, LineH(24.f));
    else if (clickable) h = std::max(h, LineH(28.f));
    return h;
}

static float SubCardH(bool active, bool clickable) {
    return 20.f + SubRowH(active, clickable) + (active ? (18.f + 6.f + 10.f + LineH(13.f)) : 0.f) + 20.f;
}

static float LineRowH() { return 18.f + LineH(16.f) + LineH(13.f) + 18.f; }

struct ScreenUi {
    float contentH = 0.f;
    RectF authTitle, authSub, userField, passField, authErr, authBtn, switchBtn;
    RectF avatar, userText, subText, gear, hero, heroShield, heroStatus, heroSub, connectBtn, mainSubCard, stats, statsGraph;
    RectF subBack, subCard, planTitle, planRows[3], buyBtn, keyHint, keyField, activateBtn, keyMsg;
    RectF setBack, snowLine, logoutBtn, stayBtn;
    bool hasAuthErr = false, hasKeyMsg = false, statsVisible = false, stayVisible = false, subCardClickable = false;
};

static void ComputeUi(ScreenUi& s) {
    const float L = 20.f, Wd = (float)W - 40.f;
    float cur = 20.f;
    auto next = [&](float h, float x, float w) -> RectF {
        RectF r(x, cur, w, h);
        cur += h + 14.f;
        return r;
    };
    auto wide = [&](float h) -> RectF { return next(h, L, Wd); };

    if (g_screen == SCR_LOGIN || g_screen == SCR_REGISTER) {
        cur += 48.f + 14.f;
        s.authTitle = wide(LineH(40.f));
        s.authSub = wide(LineH(16.f));
        cur += 16.f + 14.f;
        s.userField = wide(54.f);
        s.passField = wide(54.f);
        s.hasAuthErr = !g_loginError.empty();
        if (s.hasAuthErr) s.authErr = wide(LineH(14.f));
        s.authBtn = wide(60.f);
        s.switchBtn = wide(60.f);
    } else if (g_screen == SCR_MAIN) {
        float gearH = LineH(24.f) + 20.f;
        float rowH = std::max(48.f, gearH);
        float topY = cur;
        s.avatar = RectF(L, topY + (rowH - 48.f) * 0.5f, 48.f, 48.f);
        s.gear = RectF(L + Wd - gearH, topY + (rowH - gearH) * 0.5f, gearH, gearH);
        float tx = L + 48.f + 12.f, tw = s.gear.X - 12.f - tx;
        s.userText = RectF(tx, topY + (rowH - LineH(16.f) - LineH(13.f)) * 0.5f, tw, LineH(16.f));
        s.subText = RectF(tx, s.userText.Y + LineH(16.f), tw, LineH(13.f));
        cur += rowH + 14.f;

        float iw = Wd - 48.f, ix = L + 24.f;
        float heroH = 24.f + 108.f + 16.f + LineH(26.f) + LineH(14.f) + 22.f + 60.f + 24.f;
        s.hero = RectF(L, cur, Wd, heroH);
        s.heroShield = RectF((float)W * 0.5f - 48.f, cur + 24.f, 96.f, 108.f);
        s.heroStatus = RectF(ix, s.heroShield.Y + 108.f + 16.f, iw, LineH(26.f));
        s.heroSub = RectF(ix, s.heroStatus.Y + LineH(26.f), iw, LineH(14.f));
        s.connectBtn = RectF(ix, s.heroSub.Y + LineH(14.f) + 22.f, iw, 60.f);
        cur += heroH + 14.f;

        s.mainSubCard = wide(SubCardH(IsPremium(), true));
        s.subCardClickable = true;

        bool on = (g_state == ST_ON);
        s.statsVisible = on;
        if (on) {
            float colH = LineH(12.f) + LineH(17.f);
            float hasGraph = (g_pings.size() > 1) ? 1.f : 0.f;
            float sh = 18.f + colH + (hasGraph > 0.f ? 14.f + 40.f : 0.f) + 18.f;
            s.stats = RectF(L, cur, Wd, sh);
            s.statsGraph = RectF(L + 18.f, s.stats.Y + 18.f + colH + 14.f, Wd - 36.f, 40.f);
            cur += sh + 14.f;
        }
    } else if (g_screen == SCR_SUB) {
        s.subBack = next(48.f, L, 48.f);
        s.subCard = wide(SubCardH(IsPremium(), false));
        s.planTitle = wide(8.f + LineH(18.f));
        float rowH = std::max(std::max(LineH(18.f), LineH(12.f) + 4.f) + LineH(13.f), LineH(22.f)) + 36.f;
        for (int i = 0; i < 3; i++) s.planRows[i] = wide(rowH);
        s.buyBtn = wide(60.f);
        s.keyHint = wide(LineH(14.f));
        s.keyField = wide(54.f);
        s.activateBtn = wide(60.f);
        s.hasKeyMsg = g_keyMsgT > 0.f && !g_keyMsg.empty();
        if (s.hasKeyMsg) s.keyMsg = wide(LineH(14.f));
    } else if (g_screen == SCR_SETTINGS) {
        s.setBack = next(48.f, L, 48.f);
        s.snowLine = wide(LineRowH());
        s.logoutBtn = wide(60.f);
        s.stayVisible = g_confirmLogout;
        if (s.stayVisible) s.stayBtn = wide(60.f);
    }
    s.contentH = cur - 14.f + 20.f;
}

static float MaxScroll(const ScreenUi& s) {
    return std::max(0.f, s.contentH - (float)(H - TITLE_H));
}

static bool ScrollbarHit(const POINT& p) {
    if (p.y < TITLE_H || p.x < W - 18) return false;
    ScreenUi s; ComputeUi(s);
    return MaxScroll(s) > 0.5f;
}

static Hit HitTest(POINT p) {
    if (In(CloseRect(), p)) return H_CLOSE;
    if (In(MinRect(), p)) return H_MIN;
    if (p.y < TITLE_H || p.y >= H || p.x < 0 || p.x >= W) return H_NONE;

    ScreenUi s; ComputeUi(s);
    POINT cp = p;
    cp.y = (LONG)((float)p.y - (float)TITLE_H + g_scroll);

    switch (g_screen) {
    case SCR_LOGIN:
    case SCR_REGISTER:
        if (InRf(s.authBtn, cp)) return H_LOGIN;
        if (InRf(s.switchBtn, cp)) return H_SWITCH;
        if (InRf(s.userField, cp)) return H_FIELD_USER;
        if (InRf(s.passField, cp)) return H_FIELD_PASS;
        break;
    case SCR_MAIN:
        if (InRf(s.avatar, cp)) return H_EDIT_AVATAR;
        if (InRf(s.gear, cp)) return H_SETTINGS;
        if (InRf(s.connectBtn, cp)) return H_CONNECT;
        if (s.subCardClickable && InRf(s.mainSubCard, cp)) return H_SUBCARD;
        break;
    case SCR_SUB:
        if (InRf(s.subBack, cp)) return H_BACK;
        for (int i = 0; i < 3; i++) if (InRf(s.planRows[i], cp)) return (Hit)(H_PLAN0 + i);
        if (InRf(s.buyBtn, cp)) return H_BUY;
        if (InRf(s.keyField, cp)) return H_FIELD_KEY;
        if (InRf(s.activateBtn, cp)) return H_ACTIVATE;
        break;
    case SCR_SETTINGS:
        if (InRf(s.setBack, cp)) return H_BACK;
        if (InRf(s.snowLine, cp)) return H_SNOW;
        if (InRf(s.logoutBtn, cp)) return H_LOGOUT;
        if (s.stayVisible && InRf(s.stayBtn, cp)) return H_STAY;
        break;
    }
    return H_NONE;
}

static void GoTo(ScreenState s) {
    if (g_screen != s) {
        g_screen = s;
        g_scrTime = 0.f;
        g_scroll = 0.f;
        g_confirmLogout = false;
        g_keyFocus = false;
        if (s == SCR_SUB) { g_keyMsg.clear(); g_keyMsgT = 0.f; }
    }
}

static void AddPing(int p) {
    g_ping = p;
    g_pingFade = 0.f;
    g_pings.push_back(p);
    if (g_pings.size() > 40) g_pings.erase(g_pings.begin());
}

static void ShowError(int code) {
    switch (code) {
    case 1:  g_errMsg = L"Не найдены xray.exe / hev-socks5-tunnel.exe / wintun.dll"; break;
    case 2:  g_errMsg = L"Не удалось записать конфиг"; break;
    case 3:  g_errMsg = L"Не удалось запустить VPN"; break;
    case 5:  g_errMsg = L"Сервер не отвечает"; break;
    case 6:  g_errMsg = L"Не удалось настроить маршруты"; break;
    case 7:  g_errMsg = L"Подписка истекла"; break;
    case 8:  g_errMsg = g_errText.c_str(); break;
    case 9:  g_errMsg = L"Запустите от имени администратора"; break;
    case 10: g_errMsg = L"Не найден сетевой шлюз"; break;
    default: g_errMsg = L"Ошибка подключения"; break;
    }
    g_errUntil = GetTickCount64() + 12000;
}

static bool FileExists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static void KillProc(HANDLE& h) {
    if (!h) return;
    TerminateProcess(h, 0);
    WaitForSingleObject(h, 3000);
    CloseHandle(h);
    h = nullptr;
}

static std::mutex g_routeMutex;
static std::vector<MIB_IPFORWARD_ROW2> g_tunRoutes;
static std::vector<MIB_IPFORWARD_ROW2> g_bypassRoutes;

static bool SamePrefix(const IP_ADDRESS_PREFIX& a, const IP_ADDRESS_PREFIX& b) {
    if (a.PrefixLength != b.PrefixLength || a.Prefix.si_family != b.Prefix.si_family) return false;
    if (a.Prefix.si_family == AF_INET) return a.Prefix.Ipv4.sin_addr.s_addr == b.Prefix.Ipv4.sin_addr.s_addr;
    if (a.Prefix.si_family == AF_INET6) return memcmp(&a.Prefix.Ipv6.sin6_addr, &b.Prefix.Ipv6.sin6_addr, 16) == 0;
    return false;
}

static void RemoveTrackedList(const std::vector<MIB_IPFORWARD_ROW2>& tracked, ADDRESS_FAMILY fam) {
    if (tracked.empty()) return;
    PMIB_IPFORWARD_TABLE2 t = nullptr;
    if (GetIpForwardTable2(fam, &t) != NO_ERROR || !t) return;
    for (ULONG i = 0; i < t->NumEntries; i++) {
        for (const auto& tr : tracked) {
            if (t->Table[i].InterfaceIndex == tr.InterfaceIndex &&
                SamePrefix(t->Table[i].DestinationPrefix, tr.DestinationPrefix)) {
                DeleteIpForwardEntry2(&t->Table[i]);
                break;
            }
        }
    }
    FreeMibTable(t);
}

static void RemoveTunnelRoutes() {
    std::lock_guard<std::mutex> lk(g_routeMutex);
    RemoveTrackedList(g_tunRoutes, AF_INET);
    RemoveTrackedList(g_tunRoutes, AF_INET6);
    g_tunRoutes.clear();
    RemoveTrackedList(g_bypassRoutes, AF_INET);
    g_bypassRoutes.clear();
}

static void ResetTunnelDns();

static void StopTunnel() {
    RemoveTunnelRoutes();
    if (GetAdapterIndex(TUNNEL_NAME)) ResetTunnelDns();
    KillProc(g_hevProc);
    KillProc(g_xrayProc);
}

static int TcpPingOnce(const std::string& ip, int port, DWORD timeoutMs) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return -1;
    u_long nb = 1;
    ioctlsocket(s, FIONBIO, &nb);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons((u_short)port);
    inet_pton(AF_INET, ip.c_str(), &a.sin_addr);

    ULONGLONG t0 = GetTickCount64();
    int rc = connect(s, (sockaddr*)&a, sizeof(a));
    if (rc != 0) {
        int we = WSAGetLastError();
        if (we != WSAEWOULDBLOCK && we != WSAEINPROGRESS && we != WSAEALREADY) {
            closesocket(s);
            return -1;
        }
        fd_set wf, ef;
        FD_ZERO(&wf); FD_SET(s, &wf);
        FD_ZERO(&ef); FD_SET(s, &ef);
        timeval tv;
        tv.tv_sec = (long)(timeoutMs / 1000);
        tv.tv_usec = (long)((timeoutMs % 1000) * 1000);
        rc = select(0, nullptr, &wf, &ef, &tv);
        if (rc <= 0) { closesocket(s); return -1; }
        int soerr = 0;
        int slen = sizeof(soerr);
        if (getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&soerr, &slen) != 0 || soerr != 0) {
            closesocket(s);
            return -1;
        }
    }
    int rtt = (int)(GetTickCount64() - t0);
    closesocket(s);
    return rtt > 0 ? rtt : 1;
}

static void StartPing() {
    g_pingRun = true;
    g_pingThread = std::thread([] {
        WSADATA wsa = {}; WSAStartup(MAKEWORD(2, 2), &wsa);
        while (g_pingRun) {
            int r = TcpPingOnce(g_pingIp, 443, 1200);
            if (!g_pingRun) break;
            PostMessageW(g_hWnd, WM_APP_PING, (WPARAM)r, 0);
            for (int i = 0; i < 15 && g_pingRun; i++) Sleep(100);
        }
        WSACleanup();
    });
}

static void StopPing() {
    g_pingRun = false;
    if (g_pingThread.joinable()) g_pingThread.join();
}

static bool ReadTunnelBytes(ULONG64& rx, ULONG64& tx) {
    PMIB_IF_TABLE2 t = nullptr;
    if (GetIfTable2(&t) != NO_ERROR || !t) return false;
    bool found = false;
    for (ULONG i = 0; i < t->NumEntries; i++) {
        const MIB_IF_ROW2& r = t->Table[i];
        if (_wcsicmp(r.Alias, TUNNEL_NAME) == 0) { rx = r.InOctets; tx = r.OutOctets; found = true; break; }
    }
    FreeMibTable(t);
    return found;
}

static void SampleTraffic(ULONGLONG now) {
    double secs = (double)(now - g_lastSample) / 1000.0;
    g_lastSample = now;
    ULONG64 rx = 0, tx = 0;
    if (!ReadTunnelBytes(rx, tx)) return;
    if (g_haveBase && rx >= g_lastRx && tx >= g_lastTx && secs > 0.0) {
        ULONG64 dr = rx - g_lastRx, dtx = tx - g_lastTx;
        g_downSpeed += ((float)(dr / secs) - g_downSpeed) * 0.35f;
        g_upSpeed += ((float)(dtx / secs) - g_upSpeed) * 0.35f;
    }
    g_lastRx = rx; g_lastTx = tx; g_haveBase = true;
}

static bool StartHiddenProcess(const std::wstring& exe, const std::wstring& args, const std::wstring& workDir, HANDLE& out) {
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    std::wstring cmd = L"\"" + exe + L"\" " + args;
    std::vector<wchar_t> buf(cmd.begin(), cmd.end());
    buf.push_back(0);
    BOOL ok = CreateProcessW(exe.c_str(), buf.data(), nullptr, nullptr, FALSE,
        CREATE_NO_WINDOW, nullptr, workDir.empty() ? nullptr : workDir.c_str(), &si, &pi);
    if (!ok) return false;
    CloseHandle(pi.hThread);
    out = pi.hProcess;
    return true;
}

static int DetectSocksPort(const std::string& cfg, int fallback) {
    
    try {
        
        size_t p = cfg.find("\"inbounds\"");
        if (p == std::string::npos) p = 0;
        size_t q = cfg.find("\"port\"", p);
        if (q != std::string::npos) {
            q = cfg.find(':', q);
            if (q != std::string::npos) {
                int v = atoi(cfg.c_str() + q + 1);
                if (v > 0 && v < 65536) return v;
            }
        }
    } catch (...) {}
    return fallback;
}

static bool WriteTextFile(const std::wstring& path, const std::string& text) {
    FILE* f = nullptr;
    _wfopen_s(&f, path.c_str(), L"wb");
    if (!f) return false;
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
    return true;
}

static std::string BuildHevConfig(int socksPort) {
    char b[1024];
    sprintf_s(b,
        "tunnel:\n"
        "  name: GloamVPN\n"
        "  mtu: 8500\n"
        "  ipv4: 10.10.0.2\n"
        "  ipv6: 'fc00::2'\n"
        "socks5:\n"
        "  port: %d\n"
        "  address: 127.0.0.1\n"
        "  udp: 'udp'\n"
        "misc:\n"
        "  tcp-read-write-timeout: 300000\n"
        "  udp-read-write-timeout: 60000\n"
        "  log-level: warn\n", socksPort);
    return std::string(b);
}

static bool WaitForPort(int port, int ms) {
    for (int i = 0; i < ms / 200; i++) {
        SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s != INVALID_SOCKET) {
            sockaddr_in a = {};
            a.sin_family = AF_INET;
            a.sin_port = htons((u_short)port);
            inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
            int r = connect(s, (sockaddr*)&a, sizeof(a));
            closesocket(s);
            if (r == 0) return true;
        }
        Sleep(200);
    }
    return false;
}

static bool ProcessAlive(HANDLE h) {
    if (!h) return false;
    DWORD code = 0;
    if (!GetExitCodeProcess(h, &code)) return false;
    return code == STILL_ACTIVE;
}

static ULONG GetAdapterIndex(const wchar_t* name) {
    PMIB_IF_TABLE2 t = nullptr;
    ULONG idx = 0;
    if (GetIfTable2(&t) == NO_ERROR && t) {
        for (ULONG i = 0; i < t->NumEntries; i++) {
            if (_wcsicmp(t->Table[i].Alias, name) == 0 && t->Table[i].OperStatus == IfOperStatusUp) { idx = t->Table[i].InterfaceIndex; break; }
        }
        FreeMibTable(t);
    }
    return idx;
}

static ULONG WaitForAdapter(const wchar_t* name, int ms) {
    for (int i = 0; i < ms / 250; i++) {
        ULONG idx = GetAdapterIndex(name);
        if (idx) return idx;
        Sleep(250);
    }
    return GetAdapterIndex(name);
}

static bool FindDefaultGateway(ULONG& ifIndex, in_addr& gw) {
    ULONG tunIdx = GetAdapterIndex(TUNNEL_NAME);
    PMIB_IPFORWARD_TABLE2 t = nullptr;
    if (GetIpForwardTable2(AF_INET, &t) != NO_ERROR || !t) return false;
    bool found = false;
    ULONG bestMetric = 0xffffffff;
    for (ULONG i = 0; i < t->NumEntries; i++) {
        const MIB_IPFORWARD_ROW2& r = t->Table[i];
        if (r.DestinationPrefix.PrefixLength != 0 || r.DestinationPrefix.Prefix.Ipv4.sin_addr.s_addr != 0) continue;
        if (r.InterfaceIndex == tunIdx) continue;
        MIB_IPINTERFACE_ROW ir = {};
        ir.Family = AF_INET;
        ir.InterfaceIndex = r.InterfaceIndex;
        ULONG im = 0;
        if (GetIpInterfaceEntry(&ir) == NO_ERROR) im = ir.Metric;
        ULONG total = r.Metric + im;
        if (!found || total < bestMetric) {
            found = true;
            bestMetric = total;
            ifIndex = r.InterfaceIndex;
            gw = r.NextHop.Ipv4.sin_addr;
        }
    }
    FreeMibTable(t);
    return found;
}

static bool ApplyRoute(MIB_IPFORWARD_ROW2& row) {
    DWORD rc = CreateIpForwardEntry2(&row);
    if (rc == NO_ERROR) return true;
    if (rc == ERROR_OBJECT_ALREADY_EXISTS || rc == ERROR_ALREADY_EXISTS) {
        if (SetIpForwardEntry2(&row) == NO_ERROR) return true;
        DeleteIpForwardEntry2(&row);
        return CreateIpForwardEntry2(&row) == NO_ERROR;
    }
    return false;
}

static bool AddTrackedV4Route(const char* dst, int plen, const char* gw, ULONG ifIndex, bool bypass) {
    MIB_IPFORWARD_ROW2 row;
    InitializeIpForwardEntry(&row);
    row.InterfaceIndex = ifIndex;
    row.DestinationPrefix.Prefix.Ipv4.sin_family = AF_INET;
    row.DestinationPrefix.PrefixLength = (UCHAR)plen;
    if (inet_pton(AF_INET, dst, &row.DestinationPrefix.Prefix.Ipv4.sin_addr) != 1) return false;
    row.NextHop.Ipv4.sin_family = AF_INET;
    if (inet_pton(AF_INET, gw, &row.NextHop.Ipv4.sin_addr) != 1) return false;
    if (bypass) {
        ULONG h = ntohl(row.DestinationPrefix.Prefix.Ipv4.sin_addr.s_addr);
        if (h == 0 || (h >> 24) == 127 || (h >> 24) >= 224) return true;
    }
    row.Metric = 1;
    if (!ApplyRoute(row)) return false;
    std::lock_guard<std::mutex> lk(g_routeMutex);
    if (bypass) g_bypassRoutes.push_back(row);
    else g_tunRoutes.push_back(row);
    return true;
}

static void AddTrackedV6Route(const char* dst, int plen, const char* gw, ULONG ifIndex) {
    MIB_IPFORWARD_ROW2 row;
    InitializeIpForwardEntry(&row);
    row.InterfaceIndex = ifIndex;
    row.DestinationPrefix.Prefix.Ipv6.sin6_family = AF_INET6;
    row.DestinationPrefix.PrefixLength = (UCHAR)plen;
    if (inet_pton(AF_INET6, dst, &row.DestinationPrefix.Prefix.Ipv6.sin6_addr) != 1) return;
    row.NextHop.Ipv6.sin6_family = AF_INET6;
    if (inet_pton(AF_INET6, gw, &row.NextHop.Ipv6.sin6_addr) != 1) return;
    row.Metric = 1;
    if (!ApplyRoute(row)) return;
    std::lock_guard<std::mutex> lk(g_routeMutex);
    g_tunRoutes.push_back(row);
}

static bool RunHiddenTool(const std::wstring& exe, const std::wstring& args, DWORD timeoutMs) {
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    std::wstring cmd = L"\"" + exe + L"\" " + args;
    std::vector<wchar_t> buf(cmd.begin(), cmd.end());
    buf.push_back(0);
    if (!CreateProcessW(exe.c_str(), buf.data(), nullptr, nullptr, FALSE,
        CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return false;
    CloseHandle(pi.hThread);
    DWORD wr = WaitForSingleObject(pi.hProcess, timeoutMs);
    DWORD code = 1;
    if (wr == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
    else TerminateProcess(pi.hProcess, 1);
    CloseHandle(pi.hProcess);
    return wr == WAIT_OBJECT_0 && code == 0;
}

static void SetInterfaceLowMetric(ULONG ifIndex) {
    for (int fam = 0; fam < 2; fam++) {
        MIB_IPINTERFACE_ROW ir = {};
        ir.Family = fam == 0 ? AF_INET : AF_INET6;
        ir.InterfaceIndex = ifIndex;
        if (GetIpInterfaceEntry(&ir) == NO_ERROR) {
            ir.UseAutomaticMetric = FALSE;
            ir.Metric = 1;
            SetIpInterfaceEntry(&ir);
        }
    }
}

static void SetTunnelDns() {
    wchar_t sysdir[MAX_PATH] = {};
    if (!GetSystemDirectoryW(sysdir, MAX_PATH)) return;
    std::wstring netsh = std::wstring(sysdir) + L"\\netsh.exe";
    std::wstring pre = L"interface ipv4 ";
    std::wstring nm = L" name=\"" + std::wstring(TUNNEL_NAME) + L"\" ";
    if (!RunHiddenTool(netsh, pre + L"set dns" + nm + L"static 1.1.1.1 validate=no", 8000)) {
        RunHiddenTool(netsh, pre + L"set dns" + nm + L"static 1.1.1.1", 10000);
    }
    if (!RunHiddenTool(netsh, pre + L"add dns" + nm + L"8.8.8.8 index=2 validate=no", 8000)) {
        RunHiddenTool(netsh, pre + L"add dns" + nm + L"8.8.8.8 index=2", 10000);
    }
    std::wstring pre6 = L"interface ipv6 ";
    if (!RunHiddenTool(netsh, pre6 + L"set dns" + nm + L"static 2606:4700:4700::1111 validate=no", 8000)) {
        RunHiddenTool(netsh, pre6 + L"set dns" + nm + L"static 2606:4700:4700::1111", 10000);
    }
    if (!RunHiddenTool(netsh, pre6 + L"add dns" + nm + L"2001:4860:4860::8888 index=2 validate=no", 8000)) {
        RunHiddenTool(netsh, pre6 + L"add dns" + nm + L"2001:4860:4860::8888 index=2", 10000);
    }
}

static void ResetTunnelDns() {
    wchar_t sysdir[MAX_PATH] = {};
    if (!GetSystemDirectoryW(sysdir, MAX_PATH)) return;
    std::wstring netsh = std::wstring(sysdir) + L"\\netsh.exe";
    std::wstring nm = L" name=\"" + std::wstring(TUNNEL_NAME) + L"\" dhcp";
    RunHiddenTool(netsh, L"interface ipv4 set dns" + nm, 5000);
    RunHiddenTool(netsh, L"interface ipv6 set dns" + nm, 5000);
}

static void CollectBypassIps(const std::string& cfg, std::vector<ULONG>& out) {
    std::vector<std::string> hosts;
    hosts.push_back(Utf8(API_HOST));
    const std::string key = "\"address\"";
    size_t pos = 0;
    while ((pos = cfg.find(key, pos)) != std::string::npos) {
        size_t colon = cfg.find(':', pos + key.size());
        if (colon == std::string::npos) break;
        size_t q1 = cfg.find('"', colon + 1);
        if (q1 == std::string::npos) break;
        size_t q2 = cfg.find('"', q1 + 1);
        if (q2 == std::string::npos) break;
        std::string val = cfg.substr(q1 + 1, q2 - q1 - 1);
        if (!val.empty()) hosts.push_back(val);
        pos = q2 + 1;
    }
    auto safeV4 = [](ULONG v) {
        ULONG h = ntohl(v);
        return h != 0 && (h >> 24) != 127 && (h >> 24) < 224;
    };
    for (auto& h : hosts) {
        in_addr a = {};
        if (inet_pton(AF_INET, h.c_str(), &a) == 1) { if (safeV4(a.s_addr)) out.push_back(a.s_addr); continue; }
        addrinfo hints = {}, *res = nullptr;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        if (getaddrinfo(h.c_str(), nullptr, &hints, &res) == 0 && res) {
            for (addrinfo* p = res; p; p = p->ai_next) {
                sockaddr_in* sa = (sockaddr_in*)p->ai_addr;
                if (sa && safeV4(sa->sin_addr.s_addr)) out.push_back(sa->sin_addr.s_addr);
            }
            freeaddrinfo(res);
        }
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
}

static bool SetupTunnelRoutes(ULONG tunIfIndex, ULONG gwIfIndex, in_addr gwAddr, const std::vector<ULONG>& bypassIps) {
    RemoveTunnelRoutes();
    if (bypassIps.empty()) return false;
    char gwStr[64] = "0.0.0.0";
    inet_ntop(AF_INET, &gwAddr, gwStr, (socklen_t)sizeof(gwStr));

    for (ULONG ip : bypassIps) {
        in_addr a; a.s_addr = ip;
        char dst[64] = {};
        if (!inet_ntop(AF_INET, &a, dst, (socklen_t)sizeof(dst))) continue;
        if (!AddTrackedV4Route(dst, 32, gwStr, gwIfIndex, true)) {
            RemoveTunnelRoutes();
            return false;
        }
    }

    if (!AddTrackedV4Route("0.0.0.0", 1, "0.0.0.0", tunIfIndex, false) ||
        !AddTrackedV4Route("128.0.0.0", 1, "0.0.0.0", tunIfIndex, false)) {
        RemoveTunnelRoutes();
        return false;
    }

    AddTrackedV6Route("::", 1, "::", tunIfIndex);
    AddTrackedV6Route("8000::", 1, "::", tunIfIndex);

    SetInterfaceLowMetric(tunIfIndex);
    SetTunnelDns();

    sockaddr_in d1 = {}, d2 = {}, ds = {};
    d1.sin_family = AF_INET;
    d1.sin_port = htons(443);
    inet_pton(AF_INET, "1.1.1.1", &d1.sin_addr);
    d2.sin_family = AF_INET;
    d2.sin_port = htons(443);
    inet_pton(AF_INET, "8.8.8.8", &d2.sin_addr);
    ds.sin_family = AF_INET;
    ds.sin_port = htons(443);
    inet_pton(AF_INET, Utf8(API_HOST).c_str(), &ds.sin_addr);

    ULONG best1 = 0, best2 = 0, bestS = 0;
    bool checkOk = GetBestInterfaceEx((sockaddr*)&d1, &best1) == NO_ERROR &&
                   GetBestInterfaceEx((sockaddr*)&d2, &best2) == NO_ERROR &&
                   GetBestInterfaceEx((sockaddr*)&ds, &bestS) == NO_ERROR;
    if (!checkOk || best1 != tunIfIndex || best2 != tunIfIndex || bestS == tunIfIndex) {
        RemoveTunnelRoutes();
        return false;
    }
    return true;
}

static void ConnectWorker() {
    int err = 0;
    bool authLost = false;
    std::wstring dir = ExeDir();
    g_xrayCfgPath = dir + L"\\" + XRAY_CFG;
    g_hevCfgPath = dir + L"\\" + HEV_CFG;
    std::wstring xrayExe = dir + L"\\" + XRAY_PROC_NAME;
    std::wstring hevExe = dir + L"\\" + HEV_PROC_NAME;
    std::wstring wintun = dir + L"\\wintun.dll";
    std::vector<ULONG> bypassIps;

    WSADATA wsa = {};
    WSAStartup(MAKEWORD(2, 2), &wsa);

    if (!IsElevated()) {
        err = 9;
    } else if (!FileExists(xrayExe) || !FileExists(hevExe) || !FileExists(wintun)) {
        err = 1;
    } else {
        std::string tok = g_token;
        ApiRes c = ApiCall("POST", L"/api/config", tok, "{\"device\":\"" + JEsc(DeviceId()) + "\"}");
        std::string cfg;
        if (!c.ok || !JStr(c.body, "config", cfg) || cfg.empty()) {
            authLost = (c.code == 401);
            g_errText = authLost ? L"Сессия истекла, войдите снова"
                      : (c.ok ? L"Сервер не вернул конфиг" : c.err);
            err = 8;
        } else {
            g_socksPort = DetectSocksPort(cfg, 10808);
            if (!WriteTextFile(g_xrayCfgPath, cfg)) err = 2;
            else if (!WriteTextFile(g_hevCfgPath, BuildHevConfig(g_socksPort))) err = 2;
            else CollectBypassIps(cfg, bypassIps);
        }
    }

    if (err == 0) {
        ULONG gwIfIndex = 0;
        in_addr gwAddr = {};
        if (!FindDefaultGateway(gwIfIndex, gwAddr)) {
            err = 10;
        } else {
            StopTunnel();
            if (!StartHiddenProcess(xrayExe, L"run -c \"" + g_xrayCfgPath + L"\"", dir, g_xrayProc)) {
                err = 3;
            } else if (!WaitForPort(g_socksPort, 8000) || !ProcessAlive(g_xrayProc)) {
                err = 3;
                StopTunnel();
            } else if (!StartHiddenProcess(hevExe, L"\"" + g_hevCfgPath + L"\"", dir, g_hevProc)) {
                err = 3;
                StopTunnel();
            } else {
                ULONG tunIfIndex = WaitForAdapter(TUNNEL_NAME, 15000);
                if (!tunIfIndex || !ProcessAlive(g_hevProc)) {
                    err = 5;
                    StopTunnel();
                } else if (!SetupTunnelRoutes(tunIfIndex, gwIfIndex, gwAddr, bypassIps)) {
                    err = 6;
                    StopTunnel();
                } else {
                    bool ok = false;
                    for (int i = 0; i < 15 && !ok; i++) {
                        if (!ProcessAlive(g_xrayProc) || !ProcessAlive(g_hevProc)) break;
                        ok = TcpPingOnce("1.1.1.1", 443, 2000) >= 0;
                        if (!ok) Sleep(400);
                    }
                    if (!ok || !ProcessAlive(g_xrayProc) || !ProcessAlive(g_hevProc)) {
                        err = 5;
                        StopTunnel();
                    }
                }
            }
        }
    }

    WSACleanup();
    PostMessageW(g_hWnd, WM_APP_CONNECTED, (WPARAM)err, 0);
    if (authLost) UiPost([] { ForceLogout(L"Сессия истекла, войдите снова"); });
    g_workers--;
}

static void ShutdownVpn() {
    for (int i = 0; i < 250 && g_workers > 0; i++) Sleep(100);
    StopPing();
    StopTunnel();
}

static void ToggleConnection() {
    if (g_busy || g_closing || g_acc.user.empty()) return;

    if (g_state == ST_OFF) {
        if (!IsPremium()) { GoTo(SCR_SUB); return; }
        g_busy = true;
        g_errMsg = nullptr;
        g_workers++;
        g_state = ST_CONNECTING;
        std::thread(ConnectWorker).detach();
    }
    else {
        SampleTraffic(GetTickCount64());
        SaveCurrent();
        g_busy = true;
        g_errMsg = nullptr;
        g_workers++;
        g_state = ST_OFF;
        g_ping = -1;
        g_pings.clear();
        std::thread([] {
            StopPing();
            StopTunnel();
            g_busy = false;
            g_workers--;
            }).detach();
    }
}

static void SetError(const std::wstring& msg) { g_loginError = msg; g_shake = 1.f; }

static void ApplyMe(const std::string& j) {
    g_acc.subExpire = JNum(j, "sub_expire", g_acc.subExpire);
    g_acc.traffic = (ULONG64)JNum(j, "traffic", (long long)g_acc.traffic);
    g_acc.periodStart = JNum(j, "period_start", g_acc.periodStart);
}

static void EnterAccount(const std::string& me) {
    std::string login;
    JStr(me, "login", login);
    g_acc = Account();
    g_acc.user = FromUtf8(login);
    ApplyMe(me);
    g_acc.avatar = ReadLineFile(AvatarFile(g_acc.user));
    LoadAvatar(g_acc.avatar);
    g_inputUser.clear(); g_inputPass.clear(); g_loginError.clear();
    g_trafficShown = 0.f; g_periodBar = 0.f;
    g_priceShown = (float)PLANS[1].price; g_selPlan = 1;
    WriteSession(FromUtf8(g_token));
    GoTo(IsPremium() ? SCR_MAIN : SCR_SUB);
}

static void ForceLogout(const std::wstring& msg) {
    if (g_state == ST_ON) ToggleConnection();
    g_token.clear();
    WriteSession(L"");
    g_acc = Account();
    LoadAvatar(L"");
    g_inputFocusUser = true;
    GoTo(SCR_LOGIN);
    SetError(msg);
}

static void RefreshMe() {
    if (g_refreshing || g_token.empty() || g_acc.user.empty()) return;
    g_refreshing = true;
    std::string tok = g_token;
    std::thread([tok] {
        ApiRes r = ApiCall("GET", L"/api/me", tok, "");
        UiPost([r] {
            g_refreshing = false;
            if (r.ok) ApplyMe(r.body);
            else if (r.code == 401) ForceLogout(L"Сессия истекла, войдите снова");
        });
    }).detach();
}

static void Logout() {
    if (g_busy) return;
    if (g_state == ST_ON) ToggleConnection();
    std::string tok = g_token;
    g_token.clear();
    WriteSession(L"");
    g_acc = Account();
    LoadAvatar(L"");
    g_inputFocusUser = true;
    GoTo(SCR_LOGIN);
    std::thread([tok] { ApiCall("POST", L"/api/logout", tok, ""); }).detach();
}

static void SubmitAuth() {
    while (!g_inputUser.empty() && g_inputUser.back() == L' ') g_inputUser.pop_back();
    while (!g_inputUser.empty() && g_inputUser.front() == L' ') g_inputUser.erase(0, 1);
    if (g_inputUser.empty() || g_inputPass.empty() || g_authBusy) return;
    bool reg = (g_screen == SCR_REGISTER);
    if (reg && g_inputUser.length() < 3) { SetError(L"Логин: минимум 3 символа"); return; }
    if (reg && g_inputPass.length() < 6) { SetError(L"Пароль: минимум 6 символов"); return; }
    g_authBusy = true;
    std::string body = "{\"login\":\"" + JEsc(Utf8(g_inputUser)) + "\",\"password\":\"" + JEsc(Utf8(g_inputPass)) + "\"}";
    std::thread([reg, body] {
        ApiRes a = ApiCall("POST", reg ? L"/api/register" : L"/api/login", "", body);
        std::string tok;
        ApiRes m;
        std::wstring err = a.err;
        if (a.ok && JStr(a.body, "token", tok) && !tok.empty()) {
            m = ApiCall("GET", L"/api/me", tok, "");
            if (!m.ok) err = m.err;
        } else if (a.ok) err = L"Ошибка";
        bool good = a.ok && !tok.empty() && m.ok;
        UiPost([good, tok, m, err] {
            g_authBusy = false;
            if (good) { g_token = tok; EnterAccount(m.body); }
            else SetError(err);
        });
    }).detach();
}

static void RedeemKey() {
    if (g_inputKey.empty() || g_keyBusy) return;
    if (g_inputKey.length() != 20) { KeyResult(false, L"Неверный формат ключа"); return; }
    g_keyBusy = true;
    std::string tok = g_token, k = Utf8(g_inputKey);
    std::thread([tok, k] {
        ApiRes r = ApiCall("POST", L"/api/redeem", tok, "{\"key\":\"" + k + "\"}");
        UiPost([r] {
            g_keyBusy = false;
            if (r.ok) {
                g_acc.subExpire = JNum(r.body, "sub_expire", g_acc.subExpire);
                g_inputKey.clear();
                wchar_t b[96];
                swprintf_s(b, L"Ключ активирован: +%d дн.", (int)JNum(r.body, "days"));
                KeyResult(true, b);
                RefreshMe();
            } else if (r.code == 401) ForceLogout(L"Сессия истекла, войдите снова");
            else KeyResult(false, r.err);
        });
    }).detach();
}

static void RestoreSession() {
    std::string tok = Utf8(ReadSession());
    if (tok.empty()) return;
    g_token = tok;
    std::thread([tok] {
        ApiRes r = ApiCall("GET", L"/api/me", tok, "");
        UiPost([r] {
            if (r.ok) EnterAccount(r.body);
            else if (r.code == 401) { g_token.clear(); WriteSession(L""); }
            else SetError(r.err);
        });
    }).detach();
}

static void PasteInto(std::wstring& target, size_t maxLen) {
    if (!OpenClipboard(g_hWnd)) return;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (h) {
        const wchar_t* p = (const wchar_t*)GlobalLock(h);
        if (p) {
            for (; *p && target.length() < maxLen; p++) {
                if (*p == L'\r' || *p == L'\n') break;
                if (*p >= 32 && *p != 127) target += *p;
            }
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
}


static void KeyResult(bool ok, const std::wstring& msg) {
    g_keyMsgOk = ok;
    g_keyMsg = msg;
    g_keyMsgT = 6.f;
    if (!ok) g_keyShake = 1.f;
}


static void AddKeyChar(wchar_t c) {
    c = (wchar_t)towupper(c);
    bool valid = (c >= L'A' && c <= L'Z') || (c >= L'2' && c <= L'7');
    if (valid && g_inputKey.length() < 20) g_inputKey += c;
}

static void PasteKey() {
    if (!OpenClipboard(g_hWnd)) return;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (h) {
        const wchar_t* p = (const wchar_t*)GlobalLock(h);
        if (p) {
            for (; *p; p++) AddKeyChar(*p);
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
}

static void OpenBuyPage() {
    std::wstring url = std::wstring(BUY_URL) + L"?plan=" + PLANS[g_selPlan].code;
    ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

static void StartClose() { g_closing = true; }

static void Activate(Hit h) {
    switch (h) {
    case H_CLOSE: StartClose(); break;
    case H_MIN:   ShowWindow(g_hWnd, SW_MINIMIZE); break;
    case H_SETTINGS: GoTo(SCR_SETTINGS); break;
    case H_SUBCARD: GoTo(SCR_SUB); break;
    case H_SNOW:
        g_snowEnabled = !g_snowEnabled;
        SaveSnow(g_snowEnabled);
        break;
    case H_CONNECT: ToggleConnection(); break;
    case H_EDIT_AVATAR: SelectAvatar(); break;
    case H_LOGIN: SubmitAuth(); break;
    case H_SWITCH:
        GoTo(g_screen == SCR_LOGIN ? SCR_REGISTER : SCR_LOGIN);
        g_loginError.clear();
        break;
    case H_BUY:  OpenBuyPage(); break;
    case H_ACTIVATE: RedeemKey(); break;
    case H_BACK: GoTo(SCR_MAIN); break;
    case H_PLAN0: case H_PLAN1: case H_PLAN2: g_selPlan = h - H_PLAN0; break;
    case H_LOGOUT:
        if (g_confirmLogout) { g_confirmLogout = false; Logout(); }
        else g_confirmLogout = true;
        break;
    case H_STAY: g_confirmLogout = false; break;
    default: break;
    }
}

static void Update(float dt) {
    g_time += dt;
    g_scrTime += dt;
    ULONGLONG now = GetTickCount64();

    for (int i = 0; i < H_COUNT; i++) {
        Approach(g_hv[i], g_hit == i ? 1.f : 0.f, 14.f, dt);
        Approach(g_pressAnim[i], (g_down == i && g_hit == i) ? 1.f : 0.f, 20.f, dt);
    }
    Approach(g_press, (g_down == H_CONNECT && g_hit == H_CONNECT) ? 1.f : 0.f, 22.f, dt);
    Approach(g_conn, g_state == ST_ON ? 1.f : (g_state == ST_CONNECTING ? 0.35f : 0.f), 5.f, dt);
    for (int i = 0; i < 3; i++) Approach(g_planSel[i], g_selPlan == i ? 1.f : 0.f, 12.f, dt);
    bool auth = g_screen == SCR_LOGIN || g_screen == SCR_REGISTER;
    Approach(g_focus[0], (auth && g_inputFocusUser) ? 1.f : 0.f, 12.f, dt);
    Approach(g_focus[1], (auth && !g_inputFocusUser) ? 1.f : 0.f, 12.f, dt);
    Approach(g_focus[2], (g_screen == SCR_SUB && g_keyFocus) ? 1.f : 0.f, 12.f, dt);
    Approach(g_priceShown, (float)PLANS[g_selPlan].price, 9.f, dt);
    g_shake = std::max(0.f, g_shake - dt * 2.2f);
    g_keyShake = std::max(0.f, g_keyShake - dt * 2.2f);
    if (g_keyMsgT > 0.f) g_keyMsgT = std::max(0.f, g_keyMsgT - dt);
    g_pingFade = std::min(1.f, g_pingFade + dt * 2.5f);
    if (g_rip > 0.f) { g_rip += dt * 1.5f; if (g_rip >= 1.f) g_rip = 0.f; }

    Color hc = g_state == ST_ON ? K_MINT : (g_state == ST_CONNECTING ? K_AMBER : K_MUTED);
    g_heroColor = LerpC(g_heroColor, hc, std::min(1.f, dt * 8.f));

    ScreenUi su; ComputeUi(su);
    float ms = MaxScroll(su);
    g_scroll = std::max(0.f, std::min(ms, g_scroll));

    if (!g_acc.user.empty()) {
        Approach(g_trafficShown, (float)((double)g_acc.traffic / (double)GB), 6.f, dt);
        Approach(g_periodBar, IsPremium() ? PeriodFrac() : 0.f, 4.f, dt);
    }

    if (g_state == ST_ON && !g_busy && !IsPremium()) { ShowError(7); ToggleConnection(); }

    if (g_state == ST_ON && now - g_lastSample >= 1000) {
        SampleTraffic(now);
    }
    if (!g_acc.user.empty() && now - g_lastSave >= 15000) { g_lastSave = now; RefreshMe(); }
    if (g_state != ST_ON) { g_downSpeed *= 0.9f; g_upSpeed *= 0.9f; }

    for (auto& p : g_particles) {
        p.y += p.speed * dt;
        p.x += sinf(g_time * 0.22f + p.phase) * 6.f * dt;
        if (p.y > H + 5.f) { p.y = -5.f; p.x = (float)(std::rand() % W); }
    }

    if (g_closing) {
        g_alpha -= dt * 5.f;
        if (g_alpha <= 0.f) { g_alpha = 0.f; DestroyWindow(g_hWnd); return; }
    }
    else if (g_alpha < 1.f) {
        g_alpha = std::min(1.f, g_alpha + dt * 4.f);
    }
    BYTE a = (BYTE)(g_alpha * 255.f);
    if (a != g_lastA) {
        SetLayeredWindowAttributes(g_hWnd, 0, a, LWA_ALPHA);
        g_lastA = a;
    }
}

static void DrawWinButton(Graphics& g, RECT r, float hv, bool close) {
    float x = (float)r.left, y = (float)r.top;
    float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top);

    GraphicsPath p;
    RoundRectPath(p, x, y, w, h, 9.f);
    Color bgc = close ? Color((BYTE)(180 * hv), 229, 86, 109)
        : Color((BYTE)(30 * hv), 255, 255, 255);
    SolidBrush b(bgc);
    g.FillPath(&b, &p);

    Color ic = LerpC(K_MUTED, K_INK, hv);
    if (close) ic = LerpC(K_MUTED, Color(255, 255, 255, 255), hv);
    Pen pen(ic, 1.8f);
    pen.SetStartCap(LineCapRound);
    pen.SetEndCap(LineCapRound);
    float cx = x + w / 2.f, cy = y + h / 2.f;
    if (close) {
        float s = 4.8f;
        g.DrawLine(&pen, cx - s, cy - s, cx + s, cy + s);
        g.DrawLine(&pen, cx + s, cy - s, cx - s, cy + s);
    }
    else {
        g.DrawLine(&pen, cx - 5.f, cy + 2.f, cx + 5.f, cy + 2.f);
    }
}

static void PaintBackground(Graphics& g) {
    SolidBrush bg(K_BG);
    g.FillRectangle(&bg, 0, 0, W, H);

    if (g_snowEnabled) {
        for (auto& p : g_particles) {
            SolidBrush pb(Color(46, 238, 240, 246));
            float r = p.r * 0.6f;
            g.FillEllipse(&pb, p.x - r, p.y - r, r * 2.f, r * 2.f);
        }
    }
}

static void PaintTitleBar(Graphics& g) {
    SolidBrush tb(K_BG);
    g.FillRectangle(&tb, 0, 0, W, TITLE_H);
    Pen sep(Color(255, 32, 40, 62), 1.f);
    g.DrawLine(&sep, 18, TITLE_H - 1, W - 18, TITLE_H - 1);

    DrawLogo(g, 14.f, 11.f, 22.f);
    Txt(g, L"Gloam VPN", GetFont(14.f, true), RectF(44.f, 0.f, 240.f, (REAL)TITLE_H), K_INK, StringAlignmentNear);

    DrawWinButton(g, MinRect(), g_hv[H_MIN], false);
    DrawWinButton(g, CloseRect(), g_hv[H_CLOSE], true);
}

static void BtnDraw(Graphics& g, Hit id, const RectF& r, const std::wstring& label, bool primary = true,
    Color c1 = K_VIOLET, Color c2 = K_BLUE) {
    float k = 1.f - 0.04f * g_pressAnim[id];
    float cx = r.X + r.Width * 0.5f, cy = r.Y + r.Height * 0.5f;
    GraphicsState gs = g.Save();
    g.TranslateTransform(cx, cy);
    g.ScaleTransform(k, k);
    g.TranslateTransform(-cx, -cy);

    float sx = r.X, sy = r.Y, sw = r.Width, sh = r.Height;
    GraphicsPath p;
    RoundRectPath(p, sx, sy, sw, sh, 20.f);

    if (primary) Glow(g, sx, sy + 3.f, sw, sh, 20.f, WithA(c1, 0.75f), 0.55f, 3);

    if (primary) {
        LinearGradientBrush b(RectF(sx, sy, sw, sh), c1, c2, LinearGradientModeHorizontal);
        g.FillPath(&b, &p);
    } else {
        SolidBrush b(LerpC(K_CARD, Color(255, 34, 42, 66), g_hv[id] * 0.6f));
        g.FillPath(&b, &p);
    }

    Pen pen(Color((BYTE)((primary ? 0.25f : 0.08f) * 255.f), 255, 255, 255), 1.f);
    g.DrawPath(&pen, &p);

    Txt(g, label.c_str(), GetFont(17.f, true), RectF(sx, sy, sw, sh), Color(255, 255, 255, 255));
    g.Restore(gs);
}

static void PanelBg(Graphics& g, const RectF& r, float hv = 0.f) {
    GraphicsPath p;
    RoundRectPath(p, r.X, r.Y, r.Width, r.Height, 20.f);
    SolidBrush b(LerpC(K_CARD, Color(255, 33, 41, 64), hv * 0.5f));
    g.FillPath(&b, &p);
}

static void LineDraw(Graphics& g, const std::wstring& title, const std::wstring& sub, const std::wstring& end,
    RectF r, Hit id) {
    float hv = id != H_NONE ? g_hv[id] : 0.f;
    PanelBg(g, r, hv);
    bool sym = (end == L"●" || end == L"○");
    float ew = sym ? 30.f : 26.f;
    float tx = r.X + 18.f, tw = r.Width - 36.f - ew;
    TxtEll(g, title.c_str(), GetFont(16.f, true), RectF(tx, r.Y + 18.f, tw, LineH(16.f)), K_INK);
    TxtEll(g, sub.c_str(), GetFont(13.f, false), RectF(tx, r.Y + 18.f + LineH(16.f), tw, LineH(13.f)), K_MUTED);
    Txt(g, end.c_str(), GetFont(22.f, false, sym), RectF(r.X + r.Width - 18.f - ew, r.Y, ew, r.Height),
        LerpC(K_MUTED, K_INK, hv), StringAlignmentFar);
}

static void FieldDraw(Graphics& g, RectF r, const std::wstring& val, const std::wstring& shown,
    const std::wstring& hint, bool focused, int cursorRawLen = -1) {
    GraphicsPath p;
    RoundRectPath(p, r.X, r.Y, r.Width, r.Height, 16.f);
    SolidBrush b(LerpC(K_CARD, Color(255, 31, 38, 60), focused ? 0.6f : 0.f));
    g.FillPath(&b, &p);
    if (focused) {
        Pen fp(Color(110, 94, 230, 181), 1.f);
        g.DrawPath(&fp, &p);
    }

    Font* f = GetFont(16.f, false);
    float tx = r.X + 18.f, maxW = r.Width - 36.f;
    if (val.empty()) {
        TxtEll(g, hint.c_str(), f, RectF(tx, r.Y, maxW, r.Height), K_MUTED);
    } else {
        TxtEll(g, shown.c_str(), f, RectF(tx, r.Y, maxW, r.Height), K_INK);
    }

    if (focused && fmodf(g_time, 1.0f) < 0.55f) {
        float w = 0.f;
        if (!shown.empty()) {
            if (cursorRawLen >= 0) {
                int n = std::min((int)val.size(), cursorRawLen);
                int tp = n <= 0 ? 0 : n + (n - 1) / 5;
                std::wstring sub = shown.substr(0, std::min((int)shown.size(), tp));
                w = TextW(g, sub, f);
            } else {
                w = TextW(g, shown, f);
            }
        }
        float cx = std::min(r.X + r.Width - 20.f, tx + w + 1.f);
        Pen cp(K_MINT, 2.f);
        cp.SetStartCap(LineCapRound);
        cp.SetEndCap(LineCapRound);
        g.DrawLine(&cp, cx, r.Y + 15.f, cx, r.Y + r.Height - 15.f);
    }
}

static void HeaderDraw(Graphics& g, const std::wstring& title, const RectF& backRect) {
    float cx = backRect.X + backRect.Width * 0.5f, cy = backRect.Y + backRect.Height * 0.5f;
    SolidBrush b(LerpC(K_CARD, Color(255, 34, 42, 66), g_hv[H_BACK] * 0.6f));
    g.FillEllipse(&b, cx - 24.f, cy - 24.f, 48.f, 48.f);
    Txt(g, L"‹", GetFont(26.f), RectF(backRect.X, backRect.Y - 1.f, backRect.Width, backRect.Height), K_INK);

    RectF tr(backRect.X + backRect.Width + 14.f, backRect.Y, (float)W - backRect.X - backRect.Width - 34.f, backRect.Height);
    TxtEll(g, title.c_str(), GetFont(22.f, true), tr, K_INK);
}

static void SubCardDraw(Graphics& g, const RectF& r, bool clickable, Hit id) {
    bool active = IsPremium();
    float rowH = SubRowH(active, clickable);

    GraphicsPath p;
    RoundRectPath(p, r.X, r.Y, r.Width, r.Height, 24.f);
    Color c1 = active ? K_SUB_A1 : K_SUB_I1;
    Color c2 = active ? K_SUB_A2 : K_SUB_I2;
    LinearGradientBrush bg(RectF(r.X, r.Y, r.Width, r.Height), c1, c2, LinearGradientModeForwardDiagonal);
    g.FillPath(&bg, &p);
    Pen border(Color(41, 255, 255, 255), 1.f);
    g.DrawPath(&border, &p);

    float x = r.X + 20.f, y = r.Y + 20.f, w = r.Width - 40.f;
    float boxY = y + (rowH - 44.f) * 0.5f;

    GraphicsPath cbp;
    RoundRectPath(cbp, x, boxY, 44.f, 44.f, 14.f);
    SolidBrush cbb(Color(36, 255, 255, 255));
    g.FillPath(&cbb, &cbp);
    Txt(g, L"♛", GetFont(24.f, false, true), RectF(x, boxY, 44.f, 44.f), K_CROWN);

    float tx = x + 58.f;
    std::wstring rightTxt;
    float rightW = 0.f;
    Font* rightFont = nullptr;
    if (active) {
        rightTxt = std::to_wstring(DaysLeftSub()) + L" дн.";
        rightFont = GetFont(24.f, true);
        rightW = TextW(g, rightTxt, rightFont);
    } else if (clickable) {
        rightTxt = L"›";
        rightFont = GetFont(28.f, false);
        rightW = TextW(g, rightTxt, rightFont);
    }

    float colW = w - 58.f - (rightW > 0.f ? rightW + 12.f : 0.f);
    std::wstring title = active ? L"Premium" : L"Подписка не активна";
    std::wstring sub = active ? (L"до " + FmtDate(g_acc.subExpire)) : (L"Оформите от " + std::to_wstring(PLANS[0].price) + L" ₽");
    Color subC(179, 255, 255, 255);
    float colH = LineH(19.f) + LineH(13.f);
    float colY = y + (rowH - colH) * 0.5f;

    TxtEll(g, title.c_str(), GetFont(19.f, true), RectF(tx, colY, colW, LineH(19.f)), K_INK);
    TxtEll(g, sub.c_str(), GetFont(13.f, false), RectF(tx, colY + LineH(19.f), colW, LineH(13.f)), subC);

    if (rightW > 0.f) {
        Txt(g, rightTxt.c_str(), rightFont, RectF(x + w - rightW - 4.f, y, rightW + 4.f, rowH),
            K_INK, StringAlignmentFar);
    }

    if (active) {
        float barY = y + rowH + 18.f;
        GraphicsPath track;
        RoundRectPath(track, x, barY, w, 6.f, 3.f);
        SolidBrush tb(Color(46, 255, 255, 255));
        g.FillPath(&tb, &track);

        float fw = w * Clamp01(g_periodBar);
        if (fw > 0.5f) {
            GraphicsState gs = g.Save();
            g.SetClip(&track);
            SolidBrush wb(Color(255, 255, 255, 255));
            g.FillRectangle(&wb, x, barY, fw, 6.f);
            g.Restore(gs);
        }

        float botY = barY + 6.f + 10.f;
        wchar_t tb1[64];
        swprintf_s(tb1, L"Трафик %.1f ГБ, безлимит", g_trafficShown);
        if (g_acc.periodStart > 0) {
            int left = (int)ceilf((1.f - PeriodFrac()) * 30.f);
            std::wstring rs = L"Сброс через " + std::to_wstring(left) + L" дн.";
            Font* rf = GetFont(13.f, false);
            float rw = TextW(g, rs, rf);
            TxtEll(g, tb1, GetFont(13.f, false), RectF(x, botY, std::max(20.f, w - rw - 12.f), LineH(13.f)), K_INK);
            Txt(g, rs.c_str(), rf, RectF(x + w - rw - 2.f, botY, rw + 2.f, LineH(13.f)), subC, StringAlignmentFar);
        } else {
            Txt(g, tb1, GetFont(13.f, false), RectF(x, botY, w, LineH(13.f)), K_INK, StringAlignmentNear);
        }
    }
    (void)id;
}

static void PaintAuth(Graphics& g) {
    ScreenUi s; ComputeUi(s);
    bool reg = (g_screen == SCR_REGISTER);

    Txt(g, L"NullVPN", GetFont(40.f, true), s.authTitle, K_INK, StringAlignmentNear);
    Txt(g, reg ? L"Создайте аккаунт" : L"Войдите, чтобы подключиться", GetFont(16.f, false), s.authSub, K_MUTED, StringAlignmentNear);

    float shakeX = sinf(g_shake * 28.f) * 6.f * g_shake;
    GraphicsState gs = g.Save();
    g.TranslateTransform(shakeX, 0.f);
    FieldDraw(g, s.userField, g_inputUser, g_inputUser, L"Логин", g_inputFocusUser);
    FieldDraw(g, s.passField, g_inputPass, std::wstring(g_inputPass.length(), L'\x2022'), L"Пароль", !g_inputFocusUser);
    if (s.hasAuthErr) {
        TxtEll(g, g_loginError.c_str(), GetFont(14.f, false), s.authErr, K_RED);
    }
    g.Restore(gs);

    std::wstring lbl = g_authBusy ? L"Подождите…" : (reg ? L"Создать аккаунт" : L"Войти");
    BtnDraw(g, H_LOGIN, s.authBtn, lbl);
    BtnDraw(g, H_SWITCH, s.switchBtn, reg ? L"У меня есть аккаунт" : L"Зарегистрироваться", false);
}

static void PaintMain(Graphics& g) {
    ScreenUi s; ComputeUi(s);
    bool on = (g_state == ST_ON);

    float acx = s.avatar.X + 24.f, acy = s.avatar.Y + 24.f;
    SolidBrush ab(K_CARD);
    g.FillEllipse(&ab, acx - 24.f, acy - 24.f, 48.f, 48.f);
    if (g_avatarBitmap) {
        DrawAvatar(g, acx, acy, 24.f);
    } else {
        WCHAR ini[2] = { g_acc.user.empty() ? L'?' : (WCHAR)towupper(g_acc.user[0]), 0 };
        Txt(g, ini, GetFont(20.f, true), s.avatar, K_INK);
    }

    TxtEll(g, g_acc.user.c_str(), GetFont(16.f, true), s.userText, K_INK);
    std::wstring subLine = IsPremium() ? (L"Подписка: " + std::to_wstring(DaysLeftSub()) + L" дн.") : L"Нет подписки";
    TxtEll(g, subLine.c_str(), GetFont(13.f, false), s.subText, K_MUTED);

    Txt(g, L"⚙", GetFont(24.f, false, true), s.gear, LerpC(K_MUTED, K_INK, g_hv[H_SETTINGS]));

    Color c = g_heroColor;
    GraphicsPath hp;
    RoundRectPath(hp, s.hero.X, s.hero.Y, s.hero.Width, s.hero.Height, 32.f);
    LinearGradientBrush hb(RectF(s.hero.X, s.hero.Y, s.hero.Width, s.hero.Height), WithA(c, 0.22f), K_CARD, LinearGradientModeVertical);
    g.FillPath(&hb, &hp);
    Pen hpen(WithA(c, 0.35f), 1.f);
    g.DrawPath(&hpen, &hp);

    float sx = s.heroShield.X, sy = s.heroShield.Y, sw = s.heroShield.Width, sh = s.heroShield.Height;
    GraphicsPath shield;
    shield.AddLine(sx + sw * 0.5f, sy, sx + sw, sy + sh * 0.17f);
    shield.AddLine(sx + sw, sy + sh * 0.17f, sx + sw, sy + sh * 0.5f);
    shield.AddBezier(PointF(sx + sw, sy + sh * 0.5f), PointF(sx + sw, sy + sh * 0.76f),
        PointF(sx + sw * 0.76f, sy + sh * 0.92f), PointF(sx + sw * 0.5f, sy + sh));
    shield.AddBezier(PointF(sx + sw * 0.5f, sy + sh), PointF(sx + sw * 0.24f, sy + sh * 0.92f),
        PointF(sx, sy + sh * 0.76f), PointF(sx, sy + sh * 0.5f));
    shield.AddLine(sx, sy + sh * 0.5f, sx, sy + sh * 0.17f);
    shield.CloseFigure();

    LinearGradientBrush sb(RectF(sx, sy, sw, sh), c, WithA(c, 0.45f), LinearGradientModeVertical);
    g.FillPath(&sb, &shield);

    Pen mark(K_BG, 7.f);
    mark.SetStartCap(LineCapRound);
    mark.SetEndCap(LineCapRound);
    mark.SetLineJoin(LineJoinRound);
    if (on) {
        PointF chk[3] = { PointF(sx + sw * 0.29f, sy + sh * 0.49f), PointF(sx + sw * 0.44f, sy + sh * 0.63f), PointF(sx + sw * 0.72f, sy + sh * 0.36f) };
        g.DrawLines(&mark, chk, 3);
    } else {
        g.DrawLine(&mark, sx + sw * 0.5f, sy + sh * 0.29f, sx + sw * 0.5f, sy + sh * 0.55f);
        SolidBrush dot(K_BG);
        float dr = 7.f * 0.6f;
        g.FillEllipse(&dot, sx + sw * 0.5f - dr, sy + sh * 0.69f - dr, dr * 2.f, dr * 2.f);
    }

    const wchar_t* stTitle = on ? L"Вы защищены" : (g_state == ST_CONNECTING ? L"Подключаемся…" : L"Не защищено");
    Txt(g, stTitle, GetFont(26.f, true), s.heroStatus, K_INK);

    if (on) {
        long long sec = (long long)((GetTickCount64() - g_connectedAt) / 1000ULL);
        wchar_t tb[32];
        swprintf_s(tb, L"%02d:%02d:%02d", (int)(sec / 3600), (int)(sec / 60 % 60), (int)(sec % 60));
        Txt(g, tb, GetFont(14.f, false), s.heroSub, K_MUTED);
    } else {
        Txt(g, L"Ваш трафик идёт напрямую", GetFont(14.f, false), s.heroSub, K_MUTED);
    }

    const wchar_t* btnLbl = on ? L"Отключить" : (g_state == ST_CONNECTING ? L"Подождите…" : L"Подключить");
    BtnDraw(g, H_CONNECT, s.connectBtn, btnLbl, true, on ? K_DISC1 : K_VIOLET, on ? K_DISC2 : K_BLUE);

    SubCardDraw(g, s.mainSubCard, true, H_SUBCARD);

    if (s.statsVisible) {
        PanelBg(g, s.stats);
        float colW = (s.stats.Width - 36.f) / 3.f;
        const wchar_t* names[3] = { L"Загрузка", L"Отдача", L"Пинг" };
        wchar_t v0[32], v1[32], v2[32];
        swprintf_s(v0, L"%.1f МБ/с", g_downSpeed / 1048576.f);
        swprintf_s(v1, L"%.1f МБ/с", g_upSpeed / 1048576.f);
        if (g_ping > 0) swprintf_s(v2, L"%d мс", g_ping); else wcscpy_s(v2, L"—");
        const wchar_t* vals[3] = { v0, v1, v2 };
        float y0 = s.stats.Y + 18.f;
        for (int i = 0; i < 3; i++) {
            float x = s.stats.X + 18.f + i * colW;
            TxtEll(g, names[i], GetFont(12.f, false), RectF(x, y0, colW - 6.f, LineH(12.f)), K_MUTED);
            TxtEll(g, vals[i], GetFont(17.f, true), RectF(x, y0 + LineH(12.f), colW - 6.f, LineH(17.f)), K_INK);
        }
        if (g_pings.size() > 1) {
            float mx = 1.f;
            for (int v : g_pings) mx = std::max(mx, (float)v);
            size_t n = g_pings.size();
            std::vector<PointF> pts(n);
            for (size_t i = 0; i < n; i++) {
                float x = s.statsGraph.X + s.statsGraph.Width * (float)i / (float)(n - 1);
                float y = s.statsGraph.Y + s.statsGraph.Height * (1.f - (g_pings[i] / mx) * 0.9f);
                pts[i] = PointF(x, y);
            }
            Pen pp(K_MINT, 2.f);
            pp.SetLineJoin(LineJoinRound);
            g.DrawLines(&pp, pts.data(), (INT)n);
        }
    }
}

static void PaintSub(Graphics& g) {
    ScreenUi s; ComputeUi(s);
    HeaderDraw(g, L"Подписка", s.subBack);
    SubCardDraw(g, s.subCard, false, H_NONE);

    Txt(g, L"Выберите тариф", GetFont(18.f, true), RectF(s.planTitle.X, s.planTitle.Y + 8.f, s.planTitle.Width, s.planTitle.Height - 8.f), K_INK, StringAlignmentNear);

    for (int i = 0; i < 3; i++) {
        RectF r = s.planRows[i];
        bool sel = (g_selPlan == i);
        GraphicsPath p;
        RoundRectPath(p, r.X, r.Y, r.Width, r.Height, 20.f);
        if (sel) {
            LinearGradientBrush b(RectF(r.X, r.Y, r.Width, r.Height), WithA(K_VIOLET, 0.35f), WithA(K_BLUE, 0.18f), LinearGradientModeHorizontal);
            g.FillPath(&b, &p);
        } else {
            SolidBrush b(LerpC(K_CARD, Color(255, 32, 40, 62), g_hv[H_PLAN0 + i] * 0.5f));
            g.FillPath(&b, &p);
        }
        Pen pen(sel ? K_VIOLET : Color(18, 255, 255, 255), sel ? 2.f : 1.f);
        g.DrawPath(&pen, &p);

        float x = r.X + 18.f, y = r.Y + 18.f, w = r.Width - 36.f;
        const Plan& pl = PLANS[i];
        std::wstring mt = std::to_wstring(pl.months) + L" мес.";
        Font* mf = GetFont(18.f, true);
        Txt(g, mt.c_str(), mf, RectF(x, y, w, LineH(18.f)), K_INK, StringAlignmentNear);

        int pct = 100 - pl.price * 100 / (BASE_PRICE * pl.months);
        std::wstring pt = L"−" + std::to_wstring(pct) + L"%";
        Font* pf = GetFont(12.f, true);
        float ptw = TextW(g, pt, pf);
        float ph = LineH(12.f) + 4.f, pw = ptw + 16.f;
        float px = x + TextW(g, mt, mf) + 10.f;
        float py = y + (LineH(18.f) - ph) * 0.5f;
        GraphicsPath pp;
        RoundRectPath(pp, px, py, pw, ph, ph * 0.5f);
        SolidBrush pb(K_MINT);
        g.FillPath(&pb, &pp);
        Txt(g, pt.c_str(), pf, RectF(px, py, pw, ph), K_BG);

        std::wstring per = std::to_wstring(pl.price / pl.months) + L" ₽ в месяц";
        Txt(g, per.c_str(), GetFont(13.f, false), RectF(x, y + LineH(18.f), w - 100.f, LineH(13.f)), K_MUTED, StringAlignmentNear);

        std::wstring price = std::to_wstring(pl.price) + L" ₽";
        Txt(g, price.c_str(), GetFont(22.f, true), RectF(x, r.Y, w, r.Height), K_INK, StringAlignmentFar);
    }

    BtnDraw(g, H_BUY, s.buyBtn, L"Купить за " + std::to_wstring(PLANS[g_selPlan].price) + L" ₽");
    Txt(g, L"Или введите ключ активации", GetFont(14.f, false), s.keyHint, K_MUTED, StringAlignmentNear);

    float shakeX = sinf(g_keyShake * 28.f) * 6.f * g_keyShake;
    GraphicsState gs = g.Save();
    g.TranslateTransform(shakeX, 0.f);
    FieldDraw(g, s.keyField, g_inputKey, KeyDisplay(g_inputKey), L"XXXXX-XXXXX-XXXXX-XXXXX", g_keyFocus, (int)g_inputKey.size());
    g.Restore(gs);

    BtnDraw(g, H_ACTIVATE, s.activateBtn, L"Активировать ключ", false);
    if (s.hasKeyMsg) {
        TxtEll(g, g_keyMsg.c_str(), GetFont(14.f, false), s.keyMsg, g_keyMsgOk ? K_MINT : K_RED);
    }
}

static void PaintSettings(Graphics& g) {
    ScreenUi s; ComputeUi(s);
    HeaderDraw(g, L"Настройки", s.setBack);
    LineDraw(g, L"Снег", g_snowEnabled ? L"Включён" : L"Выключен", g_snowEnabled ? L"●" : L"○", s.snowLine, H_SNOW);
    BtnDraw(g, H_LOGOUT, s.logoutBtn, g_confirmLogout ? L"Да, выйти из аккаунта" : L"Выйти", false);
    if (s.stayVisible) BtnDraw(g, H_STAY, s.stayBtn, L"Остаться", false);
}

static void PaintScrollBar(Graphics& g, const ScreenUi& s) {
    float ms = MaxScroll(s);
    if (ms <= 0.5f) return;
    float viewH = (float)(H - TITLE_H);
    float th = std::max(32.f, viewH * viewH / s.contentH);
    float ty = (float)TITLE_H + (viewH - th) * (g_scroll / ms);
    GraphicsPath p;
    RoundRectPath(p, (float)W - 6.f, ty, 3.f, th, 1.5f);
    SolidBrush b(Color(90, 138, 147, 173));
    g.FillPath(&b, &p);
}

static void PaintErrorToast(Graphics& g) {
    if (!g_errMsg || GetTickCount64() >= g_errUntil || !*g_errMsg) return;
    Font* f = GetFont(14.f, false);
    std::wstring msg = g_errMsg;
    float tw = TextW(g, msg, f);
    float bw = std::min((float)W - 40.f, tw + 36.f);
    float bh = 46.f, bx = ((float)W - bw) * 0.5f, by = (float)H - 18.f - bh;
    GraphicsPath p;
    RoundRectPath(p, bx, by, bw, bh, 16.f);
    SolidBrush b(Color(245, 26, 32, 51));
    g.FillPath(&b, &p);
    Pen pen(Color(120, 255, 122, 133), 1.f);
    g.DrawPath(&pen, &p);
    TxtEll(g, msg.c_str(), f, RectF(bx + 14.f, by, bw - 28.f, bh), K_INK, StringAlignmentCenter);
}

static void Paint(HDC mem) {
    Graphics g(mem);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAlias);

    PaintBackground(g);

    ScreenUi su; ComputeUi(su);
    float ms = MaxScroll(su);
    g_scroll = std::max(0.f, std::min(ms, g_scroll));

    {
        GraphicsState gs = g.Save();
        g.SetClip(RectF(0.f, (REAL)TITLE_H, (REAL)W, (REAL)(H - TITLE_H)));
        g.TranslateTransform(0.f, (REAL)TITLE_H - g_scroll);
        switch (g_screen) {
        case SCR_LOGIN:
        case SCR_REGISTER: PaintAuth(g); break;
        case SCR_MAIN:     PaintMain(g); break;
        case SCR_SUB:      PaintSub(g);  break;
        case SCR_SETTINGS: PaintSettings(g); break;
        }
        g.Restore(gs);
    }

    PaintTitleBar(g);
    PaintScrollBar(g, su);
    PaintErrorToast(g);

    GraphicsPath wp;
    RoundRectPath(wp, 0.5f, 0.5f, W - 1.f, H - 1.f, 20.f);
    Pen wpn(Color(255, 38, 46, 72), 1.f);
    g.DrawPath(&wpn, &wp);
}

static void UpdateHover(HWND hwnd, POINT pt) {
    g_hit = HitTest(pt);
    if (!g_tracking) {
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        g_tracking = true;
    }
}


LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {

    case WM_CREATE: {
        g_hWnd = hwnd;
        g_ff = new FontFamily(L"Segoe UI");
        if (!g_ff->IsAvailable()) { delete g_ff; g_ff = new FontFamily(L"Arial"); }
        g_ffSemi = new FontFamily(L"Segoe UI Semibold");
        if (!g_ffSemi->IsAvailable()) { delete g_ffSemi; g_ffSemi = nullptr; }
        g_ffSym = new FontFamily(L"Segoe UI Symbol");
        if (!g_ffSym->IsAvailable()) { delete g_ffSym; g_ffSym = new FontFamily(L"Segoe UI"); }

        g_icoBig = MakeIcon(64);
        g_icoSmall = MakeIcon(32);
        SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)g_icoBig);
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_icoSmall);
        g_lastTick = GetTickCount64();
        g_lastSave = g_lastTick;
        g_priceShown = (float)PLANS[1].price;
        SetLayeredWindowAttributes(hwnd, 0, 0, LWA_ALPHA);
        SetWindowRgn(hwnd, CreateRoundRectRgn(0, 0, W + 1, H + 1, 20, 20), TRUE);
        SetTimer(hwnd, 1, 16, nullptr);

        g_snowEnabled = LoadSnow();
        for (int i = 0; i < 44; i++) {
            Particle p;
            p.x = (float)(std::rand() % W);
            p.y = (float)(std::rand() % H);
            p.r = 1.5f + (std::rand() % 100) / 100.f * 2.2f;
            p.speed = 6.f + (std::rand() % 100) / 100.f * 14.f;
            p.phase = (std::rand() % 628) / 100.f;
            p.alpha = 0.30f + (std::rand() % 100) / 100.f * 0.25f;
            g_particles.push_back(p);
        }

        RestoreSession();
        g_scrTime = 0.f;
        break;
    }

    case WM_TIMER: {
        if (wParam == 1) {
            ULONGLONG now = GetTickCount64();
            float dt = (now - g_lastTick) / 1000.f;
            g_lastTick = now;
            if (dt > 0.05f) dt = 0.05f;
            Update(dt);
            if (IsWindow(hwnd) && !IsIconic(hwnd)) InvalidateRect(hwnd, nullptr, FALSE);
        }
        break;
    }

    case WM_CHAR: {
        if (wParam == VK_ESCAPE) {
            if (g_screen == SCR_SUB || g_screen == SCR_SETTINGS) GoTo(SCR_MAIN);
            break;
        }
        if (g_screen == SCR_LOGIN || g_screen == SCR_REGISTER) {
            std::wstring* target = g_inputFocusUser ? &g_inputUser : &g_inputPass;
            size_t maxLen = g_inputFocusUser ? 20 : 32;
            if (wParam == VK_RETURN) {
                SubmitAuth();
            }
            else {
                if (wParam == VK_BACK) { if (!target->empty()) target->pop_back(); }
                else if (wParam == VK_TAB) g_inputFocusUser = !g_inputFocusUser;
                else if (wParam == 22) PasteInto(*target, maxLen);
                else if (wParam >= 32 && wParam != 127 && target->length() < maxLen) *target += (wchar_t)wParam;
                g_loginError.clear();
            }
        }
        else if (g_screen == SCR_SUB && g_keyFocus) {
            if (wParam == VK_RETURN) RedeemKey();
            else if (wParam == VK_BACK) { if (!g_inputKey.empty()) g_inputKey.pop_back(); }
            else if (wParam == 22) PasteKey();
            else AddKeyChar((wchar_t)wParam);
        }
        break;
    }

    case WM_NCHITTEST: {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ScreenToClient(hwnd, &pt);
        Hit h = HitTest(pt);
        if (h == H_CLOSE || h == H_MIN) return HTCLIENT;
        if (pt.y >= 0 && pt.y < TITLE_H) return HTCAPTION;
        return HTCLIENT;
    }

    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT && g_hit != H_NONE) {
            bool field = (g_hit == H_FIELD_USER || g_hit == H_FIELD_PASS || g_hit == H_FIELD_KEY);
            SetCursor(LoadCursor(nullptr, field ? IDC_IBEAM : IDC_HAND));
            return TRUE;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);

    case WM_MOUSEMOVE: {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        if (g_dragScroll) {
            ScreenUi su; ComputeUi(su);
            float ms = MaxScroll(su);
            float viewH = (float)(H - TITLE_H);
            float th = std::max(32.f, viewH * viewH / su.contentH);
            float track = viewH - th;
            if (track > 1.f && ms > 0.f) {
                float rel = ((float)pt.y - (float)TITLE_H - th * 0.5f) / track;
                g_scroll = std::max(0.f, std::min(ms, rel * ms));
            }
            return 0;
        }
        UpdateHover(hwnd, pt);
        break;
    }

    case WM_MOUSEWHEEL: {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ScreenToClient(hwnd, &pt);
        if (pt.y >= TITLE_H) {
            ScreenUi su; ComputeUi(su);
            float ms = MaxScroll(su);
            int d = GET_WHEEL_DELTA_WPARAM(wParam);
            g_scroll = std::max(0.f, std::min(ms, g_scroll - (d / 120.f) * 90.f));
        }
        return 0;
    }

    case WM_NCMOUSEMOVE:
        g_hit = H_NONE;
        return DefWindowProcW(hwnd, msg, wParam, lParam);

    case WM_MOUSELEAVE:
        g_tracking = false;
        g_hit = H_NONE;
        break;

    case WM_LBUTTONDOWN: {
        if (g_closing) break;
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        UpdateHover(hwnd, pt);

        if (ScrollbarHit(pt)) {
            g_dragScroll = true;
            SetCapture(hwnd);
            ScreenUi su; ComputeUi(su);
            float ms = MaxScroll(su);
            float viewH = (float)(H - TITLE_H);
            float th = std::max(32.f, viewH * viewH / su.contentH);
            float track = viewH - th;
            if (track > 1.f && ms > 0.f) {
                float rel = ((float)pt.y - (float)TITLE_H - th * 0.5f) / track;
                g_scroll = std::max(0.f, std::min(ms, rel * ms));
            }
            break;
        }

        if (g_hit == H_FIELD_USER) { g_inputFocusUser = true; break; }
        if (g_hit == H_FIELD_PASS) { g_inputFocusUser = false; break; }
        if (g_hit == H_FIELD_KEY) { g_keyFocus = true; break; }
        if (g_screen == SCR_SUB) g_keyFocus = false;

        g_down = g_hit;
        if (g_down != H_NONE) SetCapture(hwnd);
        break;
    }

    case WM_LBUTTONUP: {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        UpdateHover(hwnd, pt);
        if (g_dragScroll) {
            g_dragScroll = false;
            if (GetCapture() == hwnd) ReleaseCapture();
            break;
        }
        if (GetCapture() == hwnd) ReleaseCapture();
        Hit pressed = g_down;
        g_down = H_NONE;
        if (pressed != H_NONE && pressed == g_hit) Activate(pressed);
        break;
    }

    case WM_APP_CONNECTED:
        if ((int)wParam == 0) {
            g_state = ST_ON;
            g_connectedAt = GetTickCount64();
            g_lastSample = g_connectedAt;
            g_haveBase = false;
            g_downSpeed = g_upSpeed = 0.f;
            g_failStreak = 0;
            g_ping = -1;
            g_pings.clear();
            StartPing();
        }
        else {
            g_state = ST_OFF;
            ShowError((int)wParam);
            RefreshMe();
        }
        g_busy = false;
        break;

    case WM_APP_UI: {
        auto* f = (std::function<void()>*)lParam;
        (*f)();
        delete f;
        break;
    }

    case WM_APP_PING:
        if (g_state == ST_ON) {
            int r = (int)wParam;
            if (r >= 0) { g_failStreak = 0; AddPing(r); }
            else { g_failStreak++; g_ping = -1; }
        }
        break;

    case WM_ACTIVATE:
        return DefWindowProcW(hwnd, msg, wParam, lParam);

    case WM_CLOSE:
        StartClose();
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HGDIOBJ oldBmp = SelectObject(mem, bmp);

        Paint(mem);

        BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        break;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        if (g_state == ST_ON) SampleTraffic(GetTickCount64());
        SaveCurrent();
        ShutdownVpn();
        for (auto& kv : g_fonts) delete kv.second;
        g_fonts.clear();
        delete g_ffSemi;
        delete g_ffSym;
        delete g_ff;
        g_ff = nullptr;
        delete g_avatarBitmap;
        g_avatarBitmap = nullptr;
        if (g_icoBig) DestroyIcon(g_icoBig);
        if (g_icoSmall) DestroyIcon(g_icoSmall);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

static bool IsElevated() {
    BOOL elevated = FALSE;
    HANDLE tok = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) {
        TOKEN_ELEVATION te;
        DWORD sz = sizeof(te);
        if (GetTokenInformation(tok, TokenElevation, &te, sizeof(te), &sz))
            elevated = te.TokenIsElevated;
        CloseHandle(tok);
    }
    return elevated != FALSE;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv) LocalFree(argv);
    
    if (!IsElevated()) {
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        ShellExecuteW(nullptr, L"runas", exe, nullptr, nullptr, nCmdShow);
        return 0;
    }

    SetProcessDPIAware();
    std::srand((unsigned)std::time(nullptr));

    GdiplusStartupInput gsi;
    GdiplusStartup(&g_gdipToken, &gsi, nullptr);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"GloamVpnClass";
    wc.hbrBackground = nullptr;
    HICON appIcoBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 64, 64, LR_DEFAULTCOLOR);
    HICON appIcoSmall = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    wc.hIcon = appIcoBig ? appIcoBig : MakeIcon(64);
    wc.hIconSm = appIcoSmall ? appIcoSmall : MakeIcon(32);
    RegisterClassExW(&wc);

    int sx = (GetSystemMetrics(SM_CXSCREEN) - W) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - H) / 2;

    HWND hwnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_APPWINDOW, L"GloamVpnClass", L"Gloam VPN",
        WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
        sx, sy, W, H,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    GdiplusShutdown(g_gdipToken);
    return (int)msg.wParam;
}