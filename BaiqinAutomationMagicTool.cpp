/* ============================================================
   BaiqinAutomationMagicTool.cpp
   Adobe 全家桶联网管控工具 —— 主程序与界面实现
   版本 v2.4.2 / Copyright (C) 2026 柏钦软件工作室
   ============================================================ */

#include "BaiqinAutomationMagicTool.h"

#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")

/* ============================================================
   常量
   ============================================================ */
static const wchar_t* kIfeoRoot        = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options";
static const wchar_t* kBlockedDebugger = L"C:\\Windows\\System32\\BAMT_Blocked.exe";
static const wchar_t* kRulePrefix      = L"Block-BAMT-";

/* 配色 */
static const COLORREF CLR_PAGE      = RGB(238, 242, 247);
static const COLORREF CLR_CARD      = RGB(255, 255, 255);
static const COLORREF CLR_SOFT      = RGB(247, 249, 252);
static const COLORREF CLR_HOVER     = RGB(241, 245, 251);
static const COLORREF CLR_LINE      = RGB(227, 232, 240);
static const COLORREF CLR_LINE2     = RGB(211, 218, 230);
static const COLORREF CLR_TEXT      = RGB(30, 41, 59);
static const COLORREF CLR_TEXT2     = RGB(90, 107, 133);
static const COLORREF CLR_TEXT3     = RGB(138, 153, 176);
static const COLORREF CLR_PRIMARY   = RGB(37, 99, 235);
static const COLORREF CLR_PRIMSOFT  = RGB(234, 241, 254);
static const COLORREF CLR_OK        = RGB(15, 155, 108);
static const COLORREF CLR_OKSOFT    = RGB(230, 246, 239);
static const COLORREF CLR_WARN      = RGB(194, 117, 8);
static const COLORREF CLR_WARNSOFT  = RGB(253, 243, 226);
static const COLORREF CLR_DANGER    = RGB(212, 47, 60);
static const COLORREF CLR_DANGERSOFT= RGB(253, 236, 238);
static const COLORREF CLR_LOG_BG    = RGB(15, 23, 43);
static const COLORREF CLR_LOG_TXT   = RGB(185, 201, 224);

/* 类别点色 */
static const COLORREF CLR_KIND[4] = {
    RGB(212, 47, 60),
    RGB(109, 74, 224),
    RGB(15, 155, 108),
    RGB(21, 112, 196)
};

/* 默认屏蔽域名 */
static const wchar_t* kDefaultDomains[] = {
    L"lmlicenseservice.adobe.com",
    L"activate.adobe.com",
    L"practivate.adobe.com",
    L"cc-api-data.adobe.io",
    L"ims-na1.adobelogin.com",
    L"prod.adobegenuine.com",
    L"genuine.adobe.com",
    L"AdobeID.adobe.com",
    L"ccmd.adobe.com",
    L"hb.adobe.com",
    L"ic.adobe.com",
    L"r3.dotcom.adobe.com",
    L"sstats.adobe.com",
    L"tr.adobestats.com",
    L"dmz1a.adobe.com",
    L"adaptiveupdate-pitney.adobe.com",
    L"assets.adobedtm.com",
    L"smetrics.adobedtm.com",
    L"oobesa.adobe.com",
    L"ccmd-us-east-1.adobe.com",
    L"icc.adobe.com",
    L"r.adobestats.com",
    L"lws.adobe.com",
    L"ags.adobe.com",
    L"armmf.adobe.com",
    L"swupmf.adobe.com",
    L"swupdl.adobe.com",
    L"cc-api.adobe.io",
    L"cc-cdn.adobe.com",
    L"authorize.adobe.com",
    L"lcs-cops.adobe.io",
    L"na1r.services.adobe.com",
    L"updates.adobe.com",
    L"download.adobe.com",
    L"prerelease.adobe.com",
    L"trials.adobe.com",
    L"commerce.adobe.com",
    L"helpx.adobe.com",
    L"creativecloud.adobe.com",
    L"fonts.adobe.com",
    L"typekit.adobe.com",
    L"license.adobe.com",
    L"licensing.adobe.com",
    L"services.adobe.com",
    L"ess.adobe.com"
};

/* ============================================================
   全局
   ============================================================ */
static AppState   g_app{};
static GdiSet     g_font{};
static int        g_dpi = 96;

static inline int S(int v)
{
    return MulDiv(v, g_dpi, 96);
}

/* ============================================================
   基础工具
   ============================================================ */
static std::wstring LowerCase(const std::wstring& s)
{
    std::wstring r = s;
    for (size_t i = 0; i < r.size(); ++i)
    {
        if (r[i] >= L'A' && r[i] <= L'Z')
        {
            r[i] = static_cast<wchar_t>(r[i] - L'A' + L'a');
        }
    }
    return r;
}

static std::wstring AnsiToWide(const std::string& s)
{
    if (s.empty()) return std::wstring();
    int need = MultiByteToWideChar(CP_ACP, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (need <= 0) return std::wstring();
    std::wstring out(static_cast<size_t>(need), L'\0');
    MultiByteToWideChar(CP_ACP, 0, s.c_str(), static_cast<int>(s.size()), &out[0], need);
    return out;
}

static std::string WideToAnsi(const std::wstring& s)
{
    if (s.empty()) return std::string();
    int need = WideCharToMultiByte(CP_ACP, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    if (need <= 0) return std::string();
    std::string out(static_cast<size_t>(need), '\0');
    WideCharToMultiByte(CP_ACP, 0, s.c_str(), static_cast<int>(s.size()), &out[0], need, nullptr, nullptr);
    return out;
}

std::wstring FormatInt(int v)
{
    wchar_t buf[32];
    swprintf_s(buf, L"%d", v);
    return std::wstring(buf);
}

/* ============================================================
   产品表：把「禁哪个产品」抽象成数据，PS / PR / AE 共用一套逻辑
   ============================================================ */
struct ProductDesc
{
    const wchar_t* key;        /* 产品键 */
    const wchar_t* exe;        /* 主程序文件名 */
    const wchar_t* keyword;    /* 卸载表 DisplayName 关键字 */
    const wchar_t* regProduct; /* HKLM\SOFTWARE\Adobe 下的产品子键 */
};

static const ProductDesc kProducts[] =
{
    { L"photoshop",    L"Photoshop.exe",           L"Adobe Photoshop",     L"Photoshop"     },
    { L"premiere",     L"Adobe Premiere Pro.exe",  L"Adobe Premiere Pro",  L"Premiere Pro"  },
    { L"aftereffects", L"AfterFX.exe",             L"Adobe After Effects", L"After Effects" },
    { L"illustrator",  L"Illustrator.exe",         L"Adobe Illustrator",   L"Illustrator"   },
    { L"indesign",     L"InDesign.exe",            L"Adobe InDesign",      L"InDesign"      },
    { L"lightroom",    L"lightroom.exe",           L"Adobe Lightroom",     L"Lightroom"     },
    { L"audition",     L"Adobe Audition.exe",      L"Adobe Audition",      L"Audition"      },
    { L"mediaencoder", L"Adobe Media Encoder.exe", L"Adobe Media Encoder", L"Media Encoder" },
    { L"animate",      L"Animate.exe",             L"Adobe Animate",       L"Animate"       },
    { L"bridge",       L"Bridge.exe",              L"Adobe Bridge",        L"Bridge"        },
    { L"acrobat",      L"Acrobat.exe",             L"Adobe Acrobat",       L"Acrobat"       }
};

static const ProductDesc* FindProductByExe(const std::wstring& exe);

std::wstring ExeDirectory()
{
    wchar_t buf[1024];
    buf[0] = 0;
    GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(ARRAYSIZE(buf)));
    std::wstring p(buf);
    size_t pos = p.find_last_of(L'\\');
    if (pos == std::wstring::npos) return p;
    return p.substr(0, pos);
}

std::wstring CombinePath(const std::wstring& a, const std::wstring& b)
{
    if (a.empty()) return b;
    std::wstring r = a;
    if (!r.empty() && r[r.size() - 1] != L'\\') r += L'\\';
    r += b;
    return r;
}

bool PathExists(const std::wstring& p)
{
    DWORD attr = GetFileAttributesW(p.c_str());
    return attr != INVALID_FILE_ATTRIBUTES;
}

std::wstring FileNameOf(const std::wstring& p)
{
    size_t pos = p.find_last_of(L'\\');
    if (pos == std::wstring::npos) return p;
    return p.substr(pos + 1);
}

std::wstring TimeStamp()
{
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t buf[64];
    swprintf_s(buf, L"%04d%02d%02d_%02d%02d%02d",
               static_cast<int>(st.wYear), static_cast<int>(st.wMonth), static_cast<int>(st.wDay),
               static_cast<int>(st.wHour), static_cast<int>(st.wMinute), static_cast<int>(st.wSecond));
    return std::wstring(buf);
}

std::wstring SystemDir()
{
    wchar_t buf[MAX_PATH];
    buf[0] = 0;
    GetSystemDirectoryW(buf, MAX_PATH);
    return std::wstring(buf);
}

bool RunProcess(const std::wstring& exePath, const std::wstring& args, std::wstring& output, DWORD& exitCode)
{
    output.clear();
    exitCode = 0;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = static_cast<DWORD>(sizeof(sa));
    sa.bInheritHandle = TRUE;

    HANDLE readPipe = nullptr;
    HANDLE writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0)) return false;
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = static_cast<DWORD>(sizeof(si));
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = writePipe;
    si.hStdError = writePipe;
    si.hStdInput = nullptr;

    PROCESS_INFORMATION pi{};
    std::wstring cmd = L"\"" + exePath + L"\" " + args;
    BOOL created = CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, TRUE,
                                  CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(writePipe);
    if (!created)
    {
        CloseHandle(readPipe);
        return false;
    }

    std::string acc;
    char buf[4096];
    DWORD got = 0;
    while (ReadFile(readPipe, buf, static_cast<DWORD>(sizeof(buf) - 1), &got, nullptr) && got > 0)
    {
        acc.append(buf, got);
    }
    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD ec = 0;
    GetExitCodeProcess(pi.hProcess, &ec);
    exitCode = ec;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(readPipe);

    output = AnsiToWide(acc);
    return true;
}

bool IsProcessElevated()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    TOKEN_ELEVATION info{};
    DWORD size = sizeof(info);
    BOOL ok = GetTokenInformation(token, TokenElevation, &info, size, &size);
    CloseHandle(token);
    return ok && info.TokenIsElevated != 0;
}

bool RelaunchElevated()
{
    wchar_t path[1024];
    path[0] = 0;
    GetModuleFileNameW(nullptr, path, static_cast<DWORD>(ARRAYSIZE(path)));

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = static_cast<DWORD>(sizeof(sei));
    sei.lpVerb = L"runas";
    sei.lpFile = path;
    sei.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&sei) != FALSE;
}

/* ============================================================
   日志
   ============================================================ */
void LogPush(AppState& app, LogLevel level, const std::wstring& msg)
{
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t ts[32];
    swprintf_s(ts, L"%02d:%02d:%02d",
               static_cast<int>(st.wHour), static_cast<int>(st.wMinute), static_cast<int>(st.wSecond));

    LogEntry e;
    e.time = ts;
    e.level = level;
    e.msg = msg;
    app.logs.push_back(e);

    if (app.logs.size() > 800)
    {
        app.logs.erase(app.logs.begin(), app.logs.begin() + 200);
    }
}

/* ============================================================
   配置读写
   ============================================================ */
static std::wstring IniPath()
{
    return CombinePath(ExeDirectory(), APP_INI_FILE);
}

static int ReadInt(const wchar_t* sec, const wchar_t* key, int def, const std::wstring& path)
{
    return static_cast<int>(GetPrivateProfileIntW(sec, key, static_cast<UINT>(def), path.c_str()));
}

static void ReadStr(const wchar_t* sec, const wchar_t* key, std::wstring& out, const std::wstring& path)
{
    wchar_t buf[1024];
    buf[0] = 0;
    GetPrivateProfileStringW(sec, key, L"", buf, static_cast<DWORD>(ARRAYSIZE(buf)), path.c_str());
    out = buf;
}

/* 前向声明：默认清单构建在 ConfigLoad 里就会用到，定义在扫描区 */
static void FillDefaultTargets(AppConfig& cfg);

void ConfigLoad(AppConfig& cfg, const std::wstring& iniPath)
{
    cfg.blockOutbound = true;
    cfg.blockInbound = true;
    cfg.persistentStore = true;
    cfg.ensureFirewall = true;
    cfg.domains.clear();
    cfg.targets.clear();

    for (size_t i = 0; i < ARRAYSIZE(kDefaultDomains); ++i)
    {
        cfg.domains.push_back(kDefaultDomains[i]);
    }

    if (!PathExists(iniPath))
    {
        /* 首次在新路径运行：只建「意图清单」，不做任何磁盘 IO。
           全盘索引很慢，必须等窗口出来后在后台线程里做，否则启动就白屏。 */
        FillDefaultTargets(cfg);
        ApplyDefaultSelection(cfg);
        return;
    }

    cfg.blockOutbound   = ReadInt(L"Firewall", L"BlockOutbound", 1, iniPath) != 0;
    cfg.blockInbound    = ReadInt(L"Firewall", L"BlockInbound", 1, iniPath) != 0;
    cfg.persistentStore = ReadInt(L"Firewall", L"PersistentStore", 1, iniPath) != 0;
    cfg.ensureFirewall  = ReadInt(L"Firewall", L"EnsureProfiles", 1, iniPath) != 0;

    int domainCount = ReadInt(L"Hosts", L"Count", -1, iniPath);
    if (domainCount >= 0)
    {
        cfg.domains.clear();
        for (int i = 0; i < domainCount; ++i)
        {
            wchar_t key[32];
            swprintf_s(key, L"Domain%d", i);
            std::wstring v;
            ReadStr(L"Hosts", key, v, iniPath);
            if (!v.empty()) cfg.domains.push_back(v);
        }
    }

    int targetCount = ReadInt(L"Targets", L"Count", -1, iniPath);
    if (targetCount > 0)
    {
        cfg.targets.clear();
        for (int i = 0; i < targetCount; ++i)
        {
            wchar_t sec[32];
            swprintf_s(sec, L"T%d", i);

            std::wstring pathVal;
            std::wstring exeVal;
            std::wstring prodVal;
            std::wstring lastVal;
            ReadStr(sec, L"Path", pathVal, iniPath);       /* 旧版字段，仅作兼容 */
            ReadStr(sec, L"Exe", exeVal, iniPath);
            ReadStr(sec, L"Product", prodVal, iniPath);
            ReadStr(sec, L"LastPath", lastVal, iniPath);

            TargetItem item;
            item.path.clear();
            item.lastPath.clear();
            item.product.clear();
            item.source = PathSource::None;
            item.resolved = false;
            item.manual = ReadInt(sec, L"Manual", 0, iniPath) != 0;
            item.kind = static_cast<TargetKind>(ReadInt(sec, L"Kind", 2, iniPath));
            item.net = ReadInt(sec, L"Net", 1, iniPath) != 0;
            item.ban = ReadInt(sec, L"Ban", 0, iniPath) != 0;

            /* 新版只信 Exe；旧版从绝对路径反推文件名，把路径降级成缓存 */
            if (!exeVal.empty())
            {
                item.exe = exeVal;
            }
            else if (!pathVal.empty())
            {
                item.exe = FileNameOf(pathVal);
                if (item.manual) item.path = pathVal;
                else item.lastPath = pathVal;
            }
            if (item.exe.empty()) continue;

            item.name = item.exe;

            if (!prodVal.empty())
            {
                item.product = prodVal;
            }
            else
            {
                const ProductDesc* pd = FindProductByExe(item.exe);
                if (pd != nullptr) item.product = pd->key;
            }

            if (item.lastPath.empty() && !lastVal.empty()) item.lastPath = lastVal;
            if (item.manual && !pathVal.empty()) item.lastPath = pathVal;

            cfg.targets.push_back(item);
        }
    }

    if (cfg.targets.empty())
    {
        FillDefaultTargets(cfg);
        ApplyDefaultSelection(cfg);
    }
    /* ini 里已有清单时也不在这里解析：解析统一交给界面起来后的后台线程，
       保证「窗口先出现、路径后补齐」，换机/换盘不再卡在启动阶段 */
}

bool ConfigSave(const AppConfig& cfg, const std::wstring& iniPath)
{
    /* 不再先 DeleteFile：旧实现先删后写，一旦写入失败配置就整份消失。
       改成先留一份 .prev 回滚副本，再原地覆盖写。 */
    if (PathExists(iniPath))
    {
        const std::wstring prev = iniPath + L".prev";
        CopyFileW(iniPath.c_str(), prev.c_str(), FALSE);
    }

    WritePrivateProfileStringW(L"General", L"Version", APP_VERSION, iniPath.c_str());
    WritePrivateProfileStringW(L"Firewall", L"BlockOutbound", cfg.blockOutbound ? L"1" : L"0", iniPath.c_str());
    WritePrivateProfileStringW(L"Firewall", L"BlockInbound", cfg.blockInbound ? L"1" : L"0", iniPath.c_str());
    WritePrivateProfileStringW(L"Firewall", L"PersistentStore", cfg.persistentStore ? L"1" : L"0", iniPath.c_str());
    WritePrivateProfileStringW(L"Firewall", L"EnsureProfiles", cfg.ensureFirewall ? L"1" : L"0", iniPath.c_str());

    WritePrivateProfileStringW(L"Hosts", L"Count", FormatInt(static_cast<int>(cfg.domains.size())).c_str(), iniPath.c_str());
    for (size_t i = 0; i < cfg.domains.size(); ++i)
    {
        wchar_t key[32];
        swprintf_s(key, L"Domain%d", static_cast<int>(i));
        WritePrivateProfileStringW(L"Hosts", key, cfg.domains[i].c_str(), iniPath.c_str());
    }

    WritePrivateProfileStringW(L"Targets", L"Count", FormatInt(static_cast<int>(cfg.targets.size())).c_str(), iniPath.c_str());
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        wchar_t sec[32];
        swprintf_s(sec, L"T%d", static_cast<int>(i));

        const TargetItem& t = cfg.targets[i];
        const std::wstring cached = t.lastPath.empty() ? t.path : t.lastPath;

        /* 只存意图：Exe / Product，路径仅作校验缓存 */
        WritePrivateProfileStringW(sec, L"Exe", t.exe.c_str(), iniPath.c_str());
        WritePrivateProfileStringW(sec, L"Product", t.product.c_str(), iniPath.c_str());
        WritePrivateProfileStringW(sec, L"Path", cached.c_str(), iniPath.c_str());
        WritePrivateProfileStringW(sec, L"LastPath", cached.c_str(), iniPath.c_str());
        WritePrivateProfileStringW(sec, L"Manual", t.manual ? L"1" : L"0", iniPath.c_str());
        WritePrivateProfileStringW(sec, L"Kind", FormatInt(static_cast<int>(t.kind)).c_str(), iniPath.c_str());
        WritePrivateProfileStringW(sec, L"Net", t.net ? L"1" : L"0", iniPath.c_str());
        WritePrivateProfileStringW(sec, L"Ban", t.ban ? L"1" : L"0", iniPath.c_str());
    }

    return PathExists(iniPath);
}

/* ============================================================
   目标扫描
   ============================================================ */
static TargetKind ClassifyTarget(const std::wstring& name)
{
    std::wstring l = LowerCase(name);

    if (l == L"photoshop.exe") return TargetKind::Main;
    if (l.find(L"broker") != std::wstring::npos) return TargetKind::Core;
    if (l.find(L"tokenresolver") != std::wstring::npos) return TargetKind::Core;
    if (l.find(L"token") != std::wstring::npos) return TargetKind::Core;
    if (l.find(L"licensing") != std::wstring::npos) return TargetKind::Core;
    if (l.find(L"webview") != std::wstring::npos) return TargetKind::Ui;
    if (l.find(L"cep") != std::wstring::npos) return TargetKind::Ui;
    if (l.find(L"htmlengine") != std::wstring::npos) return TargetKind::Ui;
    return TargetKind::Background;
}

static void EnumExeDir(const std::wstring& dir, std::vector<std::wstring>& out, int depth)
{
    if (depth > 6) return;

    WIN32_FIND_DATAW fd{};
    std::wstring pattern = dir + L"\\*";
    HANDLE handle = FindFirstFileW(pattern.c_str(), &fd);
    if (handle == INVALID_HANDLE_VALUE) return;

    do
    {
        const std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;

        std::wstring full = CombinePath(dir, name);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        {
            EnumExeDir(full, out, depth + 1);
        }
        else
        {
            std::wstring l = LowerCase(name);
            if (l.size() > 4 && l.compare(l.size() - 4, 4, L".exe") == 0)
            {
                out.push_back(full);
            }
        }
    } while (FindNextFileW(handle, &fd) != FALSE);

    FindClose(handle);
}

/* ============================================================
   路径解析：把「意图」解析成本机事实
   配置只记录产品 / 文件名，路径每次运行时重新采集
   ============================================================ */

struct RootRef
{
    std::wstring dir;
    std::wstring product;
    PathSource   source;
};

/* CC 全家桶共用后台进程，与具体产品无关 */
static const wchar_t* kSharedProcs[] =
{
    L"CCXProcess.exe",
    L"CCLibrary.exe",
    L"CoreSync.exe",
    L"node.exe",
    L"LogTransport2.exe",
    L"CRLogTransport.exe",
    L"armsvc.exe",
    L"AdobeIPCBroker.exe",
    L"Adobe Desktop Service.exe",
    L"Creative Cloud.exe",
    L"Adobe Crash Processor.exe",
    L"AdobeNotificationClient.exe",
    L"AdobeCollabSync.exe",
    L"msedgewebview2.exe"
};

/* 盘符回溯改成「整机只建一次索引」：旧实现是每个 exe 各翻一遍全盘，
   48 个目标就是 48 遍磁盘遍历，换机/换路径首启能拖到十几秒以上 */
static const DWORD kExeIndexBudgetMs = 20000;

static std::wstring TrimText(const std::wstring& s)
{
    size_t b = 0;
    size_t e = s.size();
    while (b < e && (s[b] == L' ' || s[b] == L'\t')) ++b;
    while (e > b && (s[e - 1] == L' ' || s[e - 1] == L'\t' || s[e - 1] == L'\r')) --e;
    return s.substr(b, e - b);
}

static std::wstring ParentDir(const std::wstring& p)
{
    const size_t pos = p.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return p;
    return p.substr(0, pos);
}

static bool HasExeSuffix(const std::wstring& p)
{
    const std::wstring l = LowerCase(p);
    return l.size() > 4 && l.compare(l.size() - 4, 4, L".exe") == 0;
}

/* 统一把「可能是 exe 也可能是目录」的路径规整成目录 */
static std::wstring NormalizeRoot(const std::wstring& p)
{
    if (p.empty()) return p;
    if (HasExeSuffix(p) && PathExists(p)) return ParentDir(p);
    return p;
}

/* 从 DisplayIcon（"C:\x\y.exe,0" 或带引号）取目录 */
static std::wstring DirFromIconField(const std::wstring& icon)
{
    std::wstring s = TrimText(icon);
    if (!s.empty() && s[0] == L'"')
    {
        s.erase(s.begin());
        const size_t q = s.find(L'"');
        if (q != std::wstring::npos) s = s.substr(0, q);
    }
    else
    {
        const size_t comma = s.find_last_of(L',');
        if (comma != std::wstring::npos) s = s.substr(0, comma);
    }
    s = TrimText(s);
    if (s.empty()) return s;
    return NormalizeRoot(s);
}

static const ProductDesc* FindProductByExe(const std::wstring& exe)
{
    const std::wstring l = LowerCase(exe);
    for (size_t i = 0; i < ARRAYSIZE(kProducts); ++i)
    {
        if (l == LowerCase(kProducts[i].exe)) return &kProducts[i];
    }
    return nullptr;
}

static const ProductDesc* FindProductByKeyword(const std::wstring& text)
{
    const std::wstring l = LowerCase(text);
    for (size_t i = 0; i < ARRAYSIZE(kProducts); ++i)
    {
        if (l.find(LowerCase(kProducts[i].keyword)) != std::wstring::npos) return &kProducts[i];
    }
    return nullptr;
}

/* 读注册表字符串，支持 REG_SZ / REG_EXPAND_SZ，自动展开环境变量 */
static bool RegReadStrEx(HKEY root, const std::wstring& sub, const wchar_t* name,
                         DWORD view, std::wstring& out)
{
    HKEY key = nullptr;
    if (RegOpenKeyExW(root, sub.c_str(), 0, KEY_READ | view, &key) != ERROR_SUCCESS) return false;

    wchar_t buf[1024];
    buf[0] = 0;
    DWORD size = static_cast<DWORD>(sizeof(buf));
    DWORD type = 0;
    const LONG st = RegQueryValueExW(key, name, nullptr, &type,
                                     reinterpret_cast<LPBYTE>(buf), &size);
    RegCloseKey(key);

    if (st != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ)) return false;

    out.assign(buf);
    if (type == REG_EXPAND_SZ && !out.empty())
    {
        wchar_t exp[MAX_PATH * 2];
        exp[0] = 0;
        const DWORD n = ExpandEnvironmentStringsW(out.c_str(), exp,
                                                 static_cast<DWORD>(ARRAYSIZE(exp)));
        if (n > 0 && n <= ARRAYSIZE(exp)) out.assign(exp);
    }
    return !out.empty();
}

/* 收集正在运行的进程真实路径：换机、换盘时最可靠的一手事实 */
static void CollectRunningPaths(std::map<std::wstring, std::wstring>& out)
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32W pe{};
    pe.dwSize = static_cast<DWORD>(sizeof(pe));

    if (Process32FirstW(snap, &pe))
    {
        do
        {
            const std::wstring key = LowerCase(pe.szExeFile);
            if (key.empty() || out.find(key) != out.end()) continue;

            HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            if (proc == nullptr) continue;

            wchar_t buf[MAX_PATH * 2];
            buf[0] = 0;
            DWORD size = static_cast<DWORD>(ARRAYSIZE(buf));
            if (QueryFullProcessImageNameW(proc, 0, buf, &size) && size > 0)
            {
                out[key] = std::wstring(buf, size);
            }
            CloseHandle(proc);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
}

/* 卸载表：装到 D 盘、任意目录也能拿到安装位置（覆盖面最广的权威来源） */
static void CollectUninstallRoots(std::vector<RootRef>& roots)
{
    static const wchar_t* kUninstall = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall";

    for (int v = 0; v < 2; ++v)
    {
        const DWORD view = (v == 0) ? KEY_WOW64_64KEY : KEY_WOW64_32KEY;
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, kUninstall, 0, KEY_READ | view, &key) != ERROR_SUCCESS) continue;

        DWORD index = 0;
        wchar_t subName[256];
        while (true)
        {
            DWORD subLen = static_cast<DWORD>(ARRAYSIZE(subName));
            if (RegEnumKeyExW(key, index, subName, &subLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
            ++index;

            const std::wstring sub = std::wstring(kUninstall) + L"\\" + subName;
            std::wstring disp;
            if (!RegReadStrEx(HKEY_LOCAL_MACHINE, sub, L"DisplayName", view, disp)) continue;
            if (disp.empty()) continue;

            const ProductDesc* pd = FindProductByKeyword(disp);
            if (pd == nullptr && LowerCase(disp).find(L"adobe") == std::wstring::npos) continue;

            std::wstring dir;
            std::wstring loc;
            if (RegReadStrEx(HKEY_LOCAL_MACHINE, sub, L"InstallLocation", view, loc) && !loc.empty())
            {
                dir = NormalizeRoot(TrimText(loc));
            }
            if (dir.empty() || !PathExists(dir))
            {
                std::wstring icon;
                if (RegReadStrEx(HKEY_LOCAL_MACHINE, sub, L"DisplayIcon", view, icon))
                {
                    dir = DirFromIconField(icon);
                }
            }
            if (dir.empty() || !PathExists(dir)) continue;

            RootRef rr;
            rr.dir = dir;
            rr.product = (pd != nullptr) ? pd->key : L"adobe";
            rr.source = PathSource::Uninstall;
            roots.push_back(rr);

            const std::wstring parent = ParentDir(dir);
            if (LowerCase(FileNameOf(parent)).find(L"adobe") != std::wstring::npos && PathExists(parent))
            {
                RootRef pr;
                pr.dir = parent;
                pr.product = rr.product;
                pr.source = PathSource::Uninstall;
                roots.push_back(pr);
            }
        }
        RegCloseKey(key);
    }
}

/* Adobe 自家注册表：ApplicationPath（不是每个产品都写，仅作一级兜底） */
static void CollectAdobeRegRoots(std::vector<RootRef>& roots)
{
    static const wchar_t* kAdobe = L"SOFTWARE\\Adobe";

    for (int v = 0; v < 2; ++v)
    {
        const DWORD view = (v == 0) ? KEY_WOW64_64KEY : KEY_WOW64_32KEY;
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, kAdobe, 0, KEY_READ | view, &key) != ERROR_SUCCESS) continue;

        DWORD index = 0;
        wchar_t subName[256];
        while (true)
        {
            DWORD subLen = static_cast<DWORD>(ARRAYSIZE(subName));
            if (RegEnumKeyExW(key, index, subName, &subLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
            ++index;

            const std::wstring productSub = std::wstring(kAdobe) + L"\\" + subName;
            HKEY prod = nullptr;
            if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, productSub.c_str(), 0, KEY_READ | view, &prod) != ERROR_SUCCESS) continue;

            DWORD vi = 0;
            wchar_t verName[256];
            while (true)
            {
                DWORD vlen = static_cast<DWORD>(ARRAYSIZE(verName));
                if (RegEnumKeyExW(prod, vi, verName, &vlen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
                ++vi;

                std::wstring appPath;
                if (RegReadStrEx(HKEY_LOCAL_MACHINE, productSub + L"\\" + verName,
                                 L"ApplicationPath", view, appPath))
                {
                    const std::wstring dir = NormalizeRoot(appPath);
                    if (!dir.empty() && PathExists(dir))
                    {
                        RootRef rr;
                        rr.dir = dir;
                        rr.product = LowerCase(subName);
                        rr.source = PathSource::AdobeReg;
                        roots.push_back(rr);
                    }
                }
            }
            RegCloseKey(prod);
        }
        RegCloseKey(key);
    }
}

/* App Paths：少数产品会写，作第三来源 */
static void CollectAppPaths(std::map<std::wstring, std::wstring>& out)
{
    static const wchar_t* kAppPaths = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths";

    for (int v = 0; v < 2; ++v)
    {
        const DWORD view = (v == 0) ? KEY_WOW64_64KEY : KEY_WOW64_32KEY;
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, kAppPaths, 0, KEY_READ | view, &key) != ERROR_SUCCESS) continue;

        DWORD index = 0;
        wchar_t subName[256];
        while (true)
        {
            DWORD subLen = static_cast<DWORD>(ARRAYSIZE(subName));
            if (RegEnumKeyExW(key, index, subName, &subLen, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
            ++index;

            std::wstring full;
            if (RegReadStrEx(HKEY_LOCAL_MACHINE, std::wstring(kAppPaths) + L"\\" + subName,
                             nullptr, view, full))
            {
                const std::wstring k = LowerCase(subName);
                if (out.find(k) == out.end() && PathExists(full)) out[k] = full;
            }
        }
        RegCloseKey(key);
    }
}

/* 各盘约定目录：不硬编码 C:，逐盘枚举固定磁盘 */
static void AddProgramFilesRoots(std::vector<RootRef>& roots)
{
    static const wchar_t* kSubs[] =
    {
        L"Program Files\\Adobe",
        L"Program Files (x86)\\Adobe",
        L"Program Files\\Common Files\\Adobe",
        L"Program Files (x86)\\Common Files\\Adobe",
        L"ProgramData\\Adobe"
    };

    const DWORD drives = GetLogicalDrives();
    for (int i = 0; i < 26; ++i)
    {
        if ((drives & (1UL << i)) == 0) continue;
        wchar_t root[4];
        root[0] = static_cast<wchar_t>(L'A' + i);
        root[1] = L':';
        root[2] = L'\\';
        root[3] = 0;
        if (GetDriveTypeW(root) != DRIVE_FIXED) continue;

        const std::wstring base(root);
        for (size_t s = 0; s < ARRAYSIZE(kSubs); ++s)
        {
            const std::wstring dir = base + kSubs[s];
            if (!PathExists(dir)) continue;

            RootRef rr;
            rr.dir = dir;
            rr.source = PathSource::Fixed;
            roots.push_back(rr);
        }
    }
}

/* ---------- 目录内按文件名查找（限定深度，不含预算控制） ---------- */
static bool FindFileUnderRec(const std::wstring& dir, const std::wstring& keyLower,
                             int depth, int maxDepth, std::wstring& out)
{
    if (depth > maxDepth) return false;

    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;

    bool found = false;
    do
    {
        const std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;

        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        {
            const std::wstring ln = LowerCase(name);
            if (ln == L"$recycle.bin" || ln == L"system volume information") continue;
            if (FindFileUnderRec(CombinePath(dir, name), keyLower, depth + 1, maxDepth, out))
            {
                found = true;
                break;
            }
        }
        else if (LowerCase(name) == keyLower)
        {
            out = CombinePath(dir, name);
            found = true;
            break;
        }
    } while (FindNextFileW(h, &fd));

    FindClose(h);
    return found;
}

static std::wstring FindFileUnder(const std::wstring& dir, const std::wstring& keyLower, int maxDepth)
{
    std::wstring out;
    if (!PathExists(dir)) return out;
    if (FindFileUnderRec(dir, keyLower, 0, maxDepth, out)) return out;
    out.clear();
    return out;
}

/* ---------- 盘符索引：整机固定盘只遍历一次，48 个目标共享同一份结果 ---------- */
typedef std::map<std::wstring, std::wstring> ExeIndex;

static void IndexExeRecursive(const std::wstring& dir, int depth, int maxDepth,
                              DWORD start, DWORD budgetMs,
                              const wchar_t* const* skip, size_t skipCount,
                              ExeIndex& out, bool& stop)
{
    if (depth > maxDepth || stop) return;
    if (GetTickCount() - start > budgetMs) { stop = true; return; }

    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    do
    {
        if (stop) break;

        const std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;

        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        {
            const std::wstring ln = LowerCase(name);
            if (ln == L"$recycle.bin" || ln == L"system volume information") continue;

            bool skipThis = false;
            for (size_t s = 0; s < skipCount; ++s)
            {
                if (ln == skip[s])
                {
                    skipThis = true;
                    break;
                }
            }
            if (skipThis) continue;

            IndexExeRecursive(CombinePath(dir, name), depth + 1, maxDepth, start, budgetMs,
                              skip, skipCount, out, stop);
        }
        else
        {
            const std::wstring ln = LowerCase(name);
            if (ln.size() > 4 && ln.compare(ln.size() - 4, 4, L".exe") == 0
                && out.find(ln) == out.end())
            {
                out[ln] = CombinePath(dir, name);
            }
        }

        if (GetTickCount() - start > budgetMs) { stop = true; break; }
    } while (FindNextFileW(h, &fd) != FALSE);

    FindClose(h);
}

static void BuildExeIndex(ExeIndex& out, DWORD budgetMs)
{
    static const wchar_t* kSkip[] =
    {
        L"windows", L"system32", L"syswow64", L"winsxs", L"$recycle.bin",
        L"node_modules", L"driverstore", L"drivers", L"assembly", L"installer",
        L"temp", L"tmp", L"cache", L"packages", L"softwaredistribution",
        L"system volume information", L"programdata"
    };

    const DWORD start = GetTickCount();
    const DWORD drives = GetLogicalDrives();
    bool stop = false;

    for (int i = 0; i < 26 && !stop; ++i)
    {
        if ((drives & (1UL << i)) == 0) continue;

        wchar_t root[4];
        root[0] = static_cast<wchar_t>(L'A' + i);
        root[1] = L':';
        root[2] = L'\\';
        root[3] = 0;
        if (GetDriveTypeW(root) != DRIVE_FIXED) continue;

        IndexExeRecursive(std::wstring(root), 0, 4, start, budgetMs,
                          kSkip, ARRAYSIZE(kSkip), out, stop);
    }
}

/* ---------- 归属校验：只认落在已知 Adobe 根目录内的路径 ---------- */
static bool PathStartsWithDir(const std::wstring& path, const std::wstring& dir)
{
    if (path.empty() || dir.empty()) return false;

    std::wstring lp = LowerCase(path);
    std::wstring ld = LowerCase(dir);
    while (!ld.empty() && (ld[ld.size() - 1] == L'\\' || ld[ld.size() - 1] == L'/'))
    {
        ld.erase(ld.size() - 1);
    }
    if (lp.size() <= ld.size()) return false;
    if (lp.compare(0, ld.size(), ld) != 0) return false;

    const wchar_t sep = lp[ld.size()];
    return sep == L'\\' || sep == L'/';
}

static bool IsUnderAnyRoot(const std::wstring& path, const std::vector<RootRef>& roots)
{
    for (size_t i = 0; i < roots.size(); ++i)
    {
        if (PathStartsWithDir(path, roots[i].dir)) return true;
    }
    return false;
}

/* ---------- 对外：解析全部目标路径 ---------- */
void ResolveTargets(AppConfig& cfg, bool allowDiskScan)
{
    std::map<std::wstring, std::wstring> running;
    CollectRunningPaths(running);

    std::vector<RootRef> roots;
    CollectUninstallRoots(roots);
    CollectAdobeRegRoots(roots);
    AddProgramFilesRoots(roots);

    /* 盘符索引按需建一次，之后 48 个目标都查表，不再各自翻盘 */
    ExeIndex index;
    bool indexReady = false;

    /* 上次解析成功的位置也视为已知根：保证「同目录同名进程」仍能被认领 */
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        const std::wstring& lp = cfg.targets[i].lastPath;
        if (lp.empty() || !PathExists(lp)) continue;

        RootRef rr;
        rr.dir = ParentDir(lp);
        rr.source = PathSource::Cache;
        roots.push_back(rr);
    }

    std::map<std::wstring, std::wstring> appPaths;
    CollectAppPaths(appPaths);

    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        TargetItem& t = cfg.targets[i];

        if (t.exe.empty() && !t.path.empty()) t.exe = FileNameOf(t.path);
        if (t.name.empty()) t.name = t.exe;
        if (t.exe.empty())
        {
            t.resolved = false;
            t.source = PathSource::None;
            t.path.clear();
            continue;
        }

        const std::wstring key = LowerCase(t.exe);

        /* 1 手动添加：路径就是权威，不做自动改写 */
        if (t.manual)
        {
            const bool ok = PathExists(t.path);
            t.resolved = ok;
            t.source = ok ? PathSource::Manual : PathSource::None;
            if (ok) t.lastPath = t.path;
            continue;
        }

        /* 2 正在运行：必须是 Adobe 目录内的同名进程才算数，避免被豆包 / Edge 抢走 */
        {
            std::map<std::wstring, std::wstring>::iterator it = running.find(key);
            if (it != running.end() && PathExists(it->second)
                && IsUnderAnyRoot(it->second, roots))
            {
                t.path = it->second;
                t.source = PathSource::Process;
                t.resolved = true;
                t.lastPath = t.path;
                continue;
            }
        }

        /* 3 ini 缓存：先校验再用，失效即弃 */
        if (!t.lastPath.empty() && PathExists(t.lastPath)
            && LowerCase(FileNameOf(t.lastPath)) == key)
        {
            t.path = t.lastPath;
            t.source = PathSource::Cache;
            t.resolved = true;
            continue;
        }

        /* 4 已知根目录直接拼 */
        for (size_t r = 0; r < roots.size(); ++r)
        {
            const std::wstring cand = CombinePath(roots[r].dir, t.exe);
            if (PathExists(cand))
            {
                t.path = cand;
                t.source = roots[r].source;
                t.resolved = true;
                t.lastPath = cand;
                break;
            }
        }
        if (t.resolved) continue;

        /* 5 根目录下限定深度搜索（应对 Required / libs 等子目录差异） */
        for (size_t r = 0; r < roots.size(); ++r)
        {
            const std::wstring found = FindFileUnder(roots[r].dir, key, 3);
            if (!found.empty())
            {
                t.path = found;
                t.source = roots[r].source;
                t.resolved = true;
                t.lastPath = found;
                break;
            }
        }
        if (t.resolved) continue;

        /* 6 App Paths */
        {
            std::map<std::wstring, std::wstring>::iterator it = appPaths.find(key);
            if (it != appPaths.end())
            {
                t.path = it->second;
                t.source = PathSource::AppPaths;
                t.resolved = true;
                t.lastPath = t.path;
                continue;
            }
        }

        /* 7 盘符索引：整机只遍历一次，48 个目标共享同一份结果 */
        if (allowDiskScan)
        {
            if (!indexReady)
            {
                BuildExeIndex(index, kExeIndexBudgetMs);
                indexReady = true;
            }

            std::map<std::wstring, std::wstring>::const_iterator ix = index.find(key);
            if (ix != index.end() && PathExists(ix->second))
            {
                t.path = ix->second;
                t.source = PathSource::Scan;
                t.resolved = true;
                t.lastPath = t.path;
                continue;
            }
        }

        /* 解析失败：不再保留幽灵路径，交给界面标灰 */
        t.resolved = false;
        t.source = PathSource::None;
        t.path.clear();
    }
}

int CountResolved(const AppConfig& cfg)
{
    int n = 0;
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        if (cfg.targets[i].resolved) ++n;
    }
    return n;
}

const wchar_t* PathSourceLabel(PathSource s)
{
    switch (s)
    {
    case PathSource::Manual:    return L"手动";
    case PathSource::Process:   return L"运行中";
    case PathSource::Cache:     return L"缓存";
    case PathSource::Uninstall: return L"卸载表";
    case PathSource::AdobeReg:  return L"Adobe 注册表";
    case PathSource::AppPaths:  return L"App Paths";
    case PathSource::Scan:      return L"盘符扫描";
    case PathSource::Fixed:     return L"约定目录";
    default:                    return L"未解析";
    }
}

std::wstring BuildResolveSummary(const AppConfig& cfg)
{
    const int total = static_cast<int>(cfg.targets.size());
    const int ok = CountResolved(cfg);
    if (total == 0) return L"尚未发现程序，点击「扫描本机」开始发现";

    int byReg = 0;
    int byUni = 0;
    int byLive = 0;
    int byDir = 0;
    int byManual = 0;

    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        const TargetItem& t = cfg.targets[i];
        if (!t.resolved) continue;
        switch (t.source)
        {
        case PathSource::AdobeReg:
            ++byReg;
            break;
        case PathSource::Uninstall:
        case PathSource::AppPaths:
            ++byUni;
            break;
        case PathSource::Process:
        case PathSource::Cache:
            ++byLive;
            break;
        case PathSource::Fixed:
        case PathSource::Scan:
            ++byDir;
            break;
        default:
            ++byManual;
            break;
        }
    }

    std::wstring s = L"路径已解析 " + FormatInt(ok) + L" / " + FormatInt(total)
        + L" · 注册表 " + FormatInt(byReg)
        + L" · 卸载表 " + FormatInt(byUni)
        + L" · 进程/缓存 " + FormatInt(byLive)
        + L" · 目录 " + FormatInt(byDir)
        + L" · 手动 " + FormatInt(byManual);
    if (ok < total) s += L" · 未解析项标灰，可点「扫描本机」重试";
    return s;
}

/* 只建「意图清单」，不做任何磁盘 IO：窗口出现前唯一允许执行的准备工作 */
static void FillDefaultTargets(AppConfig& cfg)
{
    /* 1 各产品主程序：只写意图，路径交给解析器 */
    for (size_t i = 0; i < ARRAYSIZE(kProducts); ++i)
    {
        TargetItem it;
        it.name = kProducts[i].exe;
        it.exe = kProducts[i].exe;
        it.product = kProducts[i].key;
        it.path.clear();
        it.lastPath.clear();
        it.kind = TargetKind::Main;
        it.source = PathSource::None;
        it.resolved = false;
        it.manual = false;
        it.net = true;
        it.ban = false;
        cfg.targets.push_back(it);
    }

    /* 2 CC 全家桶共用后台进程 */
    for (size_t i = 0; i < ARRAYSIZE(kSharedProcs); ++i)
    {
        TargetItem it;
        it.name = kSharedProcs[i];
        it.exe = kSharedProcs[i];
        it.product = L"shared";
        it.path.clear();
        it.lastPath.clear();
        it.kind = ClassifyTarget(kSharedProcs[i]);
        it.source = PathSource::None;
        it.resolved = false;
        it.manual = false;
        it.net = true;
        it.ban = false;
        cfg.targets.push_back(it);
    }
}

void ScanAdobeTargets(AppConfig& cfg, bool allowDiskScan)
{
    /* 记住旧勾选与手工条目：扫描不能冲掉用户的选择 */
    std::map<std::wstring, std::pair<bool, bool> > oldSel;
    std::vector<TargetItem> manualItems;
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        const TargetItem& t = cfg.targets[i];
        const std::wstring key = LowerCase(t.exe.empty() ? t.name : t.exe);
        if (!key.empty()) oldSel[key] = std::make_pair(t.net, t.ban);
        if (t.manual && !t.path.empty()) manualItems.push_back(t);
    }

    cfg.targets.clear();
    FillDefaultTargets(cfg);

    /* 3 解析：是否允许盘符索引由调用方决定（扫描本机才开启） */
    ResolveTargets(cfg, allowDiskScan);

    /* 4 对已定位的产品目录递归收集同目录其它 exe，保留原有细分粒度 */
    struct ExtraExe
    {
        std::wstring path;
        PathSource   source;
    };

    std::map<std::wstring, ExtraExe> extra;
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        const TargetItem& t = cfg.targets[i];
        if (!t.resolved || t.product == L"shared") continue;

        std::vector<std::wstring> local;
        EnumExeDir(ParentDir(t.path), local, 0);
        for (size_t j = 0; j < local.size(); ++j)
        {
            const std::wstring lk = LowerCase(local[j]);
            if (extra.find(lk) == extra.end())
            {
                ExtraExe ex;
                ex.path = local[j];
                ex.source = t.source;
                extra[lk] = ex;
            }
        }
    }

    std::map<std::wstring, bool> present;
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        if (cfg.targets[i].resolved) present[LowerCase(cfg.targets[i].path)] = true;
    }

    for (std::map<std::wstring, ExtraExe>::const_iterator it = extra.begin(); it != extra.end(); ++it)
    {
        if (present.find(it->first) != present.end()) continue;

        TargetItem nt;
        nt.path = it->second.path;
        nt.exe = FileNameOf(nt.path);
        nt.name = nt.exe;
        nt.product.clear();
        nt.kind = ClassifyTarget(nt.exe);
        nt.source = it->second.source;
        nt.resolved = true;
        nt.manual = false;
        nt.lastPath = nt.path;
        nt.net = true;
        nt.ban = false;
        cfg.targets.push_back(nt);
    }

    /* 5 本机不存在的幽灵条目剔除（手工条目始终保留） */
    std::vector<TargetItem> keep;
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        const TargetItem& t = cfg.targets[i];
        if (!t.resolved && !t.manual) continue;
        keep.push_back(t);
    }
    for (size_t i = 0; i < manualItems.size(); ++i)
    {
        keep.push_back(manualItems[i]);
    }
    cfg.targets.swap(keep);

    /* 6 默认勾选 + 还原用户旧选择 */
    ApplyDefaultSelection(cfg);
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        TargetItem& t = cfg.targets[i];
        const std::wstring key = LowerCase(t.exe);
        std::map<std::wstring, std::pair<bool, bool> >::iterator it = oldSel.find(key);
        if (it != oldSel.end())
        {
            t.net = it->second.first;
            t.ban = it->second.second;
        }
    }
}

static bool IsSilentServiceName(const std::wstring& name)
{
    const std::wstring l = LowerCase(name);

    for (size_t i = 0; i < ARRAYSIZE(kSharedProcs); ++i)
    {
        if (l == LowerCase(kSharedProcs[i])) return true;
    }

    /* 授权链路 / 遥测类：默认一并禁启动 */
    if (l.find(L"broker") != std::wstring::npos) return true;
    if (l.find(L"tokenresolver") != std::wstring::npos) return true;
    if (l.find(L"logtransport") != std::wstring::npos) return true;
    if (l.find(L"coresync") != std::wstring::npos) return true;
    if (l.find(L"armsvc") != std::wstring::npos) return true;
    return false;
}

void ApplyDefaultSelection(AppConfig& cfg)
{
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        const std::wstring key = cfg.targets[i].exe.empty() ? cfg.targets[i].name : cfg.targets[i].exe;
        cfg.targets[i].net = true;
        cfg.targets[i].ban = IsSilentServiceName(key);
    }
}

/* ============================================================
   后台路径解析：窗口先出来，扫描在工作线程里跑
   ============================================================ */
#define WM_APP_RESOLVE_DONE (WM_APP + 42)

enum ResolveMode
{
    RESOLVE_ONLY = 0,   /* 启动时的轻量对齐，不做盘符索引 */
    RESOLVE_SCAN = 1    /* 用户点「扫描本机」，允许全盘索引 */
};

struct ResolveJob
{
    HWND        hwnd;
    AppConfig*  cfg;
    ResolveMode mode;
};

static DWORD WINAPI ResolveThreadProc(LPVOID param)
{
    ResolveJob* job = static_cast<ResolveJob*>(param);
    if (job == nullptr) return 0;

    /* 线程只碰自己那份拷贝，主线程的 g_app.cfg 保持只读，避免竞态 */
    if (job->mode == RESOLVE_SCAN)
    {
        ScanAdobeTargets(*job->cfg, true);
    }
    else
    {
        ResolveTargets(*job->cfg, false);
    }

    PostMessageW(job->hwnd, WM_APP_RESOLVE_DONE, 0, reinterpret_cast<LPARAM>(job));
    return 0;
}

static bool StartResolveJob(AppState& app, ResolveMode mode)
{
    if (app.resolving || app.hwnd == nullptr) return false;

    ResolveJob* job = new ResolveJob();
    job->hwnd = app.hwnd;
    job->mode = mode;
    job->cfg  = new AppConfig();

    job->cfg->blockOutbound   = app.cfg.blockOutbound;
    job->cfg->blockInbound    = app.cfg.blockInbound;
    job->cfg->persistentStore = app.cfg.persistentStore;
    job->cfg->ensureFirewall  = app.cfg.ensureFirewall;
    job->cfg->domains         = app.cfg.domains;
    job->cfg->targets         = app.cfg.targets;

    app.resolving = true;
    app.resolveSummary = L"正在解析本机路径…";
    InvalidateAll(app.hwnd);

    HANDLE th = CreateThread(nullptr, 0, ResolveThreadProc, job, 0, nullptr);
    if (th == nullptr)
    {
        delete job->cfg;
        delete job;
        app.resolving = false;
        app.resolveSummary = BuildResolveSummary(app.cfg);
        return false;
    }
    CloseHandle(th);
    return true;
}

static void ApplyResolveJob(AppState& app, ResolveJob* job)
{
    if (job == nullptr) return;

    const ResolveMode mode = job->mode;

    if (mode == RESOLVE_SCAN)
    {
        /* 扫描会重建清单，直接整体换掉 */
        app.cfg.targets.swap(job->cfg->targets);
        app.cfg.domains.swap(job->cfg->domains);
        app.scrollTargets = 0;
    }
    else
    {
        /* 轻量对齐只回填路径字段，用户本次的勾选状态一律保留 */
        const size_t n = app.cfg.targets.size() < job->cfg->targets.size()
                       ? app.cfg.targets.size() : job->cfg->targets.size();
        for (size_t i = 0; i < n; ++i)
        {
            const TargetItem& src = job->cfg->targets[i];
            TargetItem& dst = app.cfg.targets[i];
            if (dst.manual) continue;
            dst.path     = src.path;
            dst.lastPath = src.lastPath;
            dst.source   = src.source;
            dst.resolved = src.resolved;
        }
    }

    delete job->cfg;
    delete job;

    app.resolving = false;
    app.resolveSummary = BuildResolveSummary(app.cfg);

    /* 解析结果落盘，换路径第二次起就不必再找 */
    ConfigSave(app.cfg, IniPath());

    if (mode == RESOLVE_SCAN)
    {
        LogPush(app, LV_OK, L"扫描完成：" + FormatInt(static_cast<int>(app.cfg.targets.size()))
                + L" 个程序，路径已解析 " + FormatInt(CountResolved(app.cfg)));
    }

    InvalidateAll(app.hwnd);
}

bool AddTargetByPath(AppConfig& cfg, const std::wstring& exePath, std::wstring* err)
{
    if (!PathExists(exePath))
    {
        if (err) *err = L"文件不存在";
        return false;
    }

    const std::wstring l = LowerCase(exePath);
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        if (!cfg.targets[i].path.empty() && LowerCase(cfg.targets[i].path) == l)
        {
            if (err) *err = L"该程序已在列表中";
            return false;
        }
    }

    const ProductDesc* pd = FindProductByExe(FileNameOf(exePath));

    TargetItem item;
    item.path = exePath;
    item.exe = FileNameOf(exePath);
    item.name = item.exe;
    item.product = (pd != nullptr) ? pd->key : L"";
    item.kind = ClassifyTarget(item.exe);
    item.source = PathSource::Manual;
    item.resolved = true;
    item.manual = true;
    item.lastPath = exePath;
    item.net = true;
    item.ban = IsSilentServiceName(item.exe);
    cfg.targets.push_back(item);
    return true;
}

/* ============================================================
   防火墙
   ============================================================ */
static unsigned int Fnv1a(const std::wstring& s)
{
    unsigned int h = 2166136261u;
    for (size_t i = 0; i < s.size(); ++i)
    {
        h ^= static_cast<unsigned int>(s[i] & 0xFFFF);
        h *= 16777619u;
    }
    return h;
}

std::wstring FirewallRuleName(const std::wstring& exePath)
{
    wchar_t buf[64];
    swprintf_s(buf, L"%s%08X", kRulePrefix, Fnv1a(LowerCase(exePath)));
    return std::wstring(buf);
}

static bool Netsh(const std::wstring& args, std::wstring* output)
{
    std::wstring out;
    DWORD ec = 0;
    if (!RunProcess(CombinePath(SystemDir(), L"netsh.exe"), args, out, ec))
    {
        if (output) *output = L"无法调用 netsh";
        return false;
    }
    if (output) *output = out;
    return ec == 0;
}

bool FirewallEnsureProfiles(AppState& app)
{
    std::wstring out;
    Netsh(L"advfirewall set allprofiles state on", &out);
    LogPush(app, LV_OK, L"已启用域 / 专用 / 公用三套防火墙配置");
    return true;
}

static bool FirewallDeleteRule(const std::wstring& ruleName)
{
    std::wstring args = L"advfirewall firewall delete rule name=\"" + ruleName + L"\"";
    std::wstring out;
    return Netsh(args, &out);
}

bool FirewallApplyRule(AppState& app, const TargetItem& item, std::wstring* err)
{
    const std::wstring ruleName = FirewallRuleName(item.path);
    FirewallDeleteRule(ruleName);

    if (app.cfg.blockOutbound)
    {
        std::wstring args = L"advfirewall firewall add rule name=\"" + ruleName
            + L"\" dir=out action=block program=\"" + item.path + L"\" enable=yes profile=any";
        std::wstring out;
        if (!Netsh(args, &out))
        {
            if (err) *err = L"出站规则创建失败：" + out;
            return false;
        }
    }

    if (app.cfg.blockInbound)
    {
        const std::wstring inName = ruleName + L"-IN";
        FirewallDeleteRule(inName);
        std::wstring args = L"advfirewall firewall add rule name=\"" + inName
            + L"\" dir=in action=block program=\"" + item.path + L"\" enable=yes profile=any";
        std::wstring out;
        if (!Netsh(args, &out))
        {
            if (err) *err = L"入站规则创建失败：" + out;
            return false;
        }
    }

    return true;
}

bool FirewallRemoveAll(AppState& app)
{
    bool allOk = true;
    for (size_t i = 0; i < app.cfg.targets.size(); ++i)
    {
        const std::wstring ruleName = FirewallRuleName(app.cfg.targets[i].path);
        if (!FirewallDeleteRule(ruleName)) allOk = false;
        FirewallDeleteRule(ruleName + L"-IN");
    }
    return allOk;
}

/* ============================================================
   注册表（IFEO）
   ============================================================ */
bool RegistryBanProcess(AppState& app, const std::wstring& exePath, std::wstring* err)
{
    (void)app;

    const std::wstring exeName = FileNameOf(exePath);
    const std::wstring sub = std::wstring(kIfeoRoot) + L"\\" + exeName;

    const DWORD views[2] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
    for (size_t i = 0; i < 2; ++i)
    {
        HKEY key = nullptr;
        if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, sub.c_str(), 0, nullptr, 0,
                            KEY_SET_VALUE | KEY_QUERY_VALUE | views[i],
                            nullptr, &key, nullptr) != ERROR_SUCCESS)
        {
            if (err) *err = L"无法写入 IFEO 注册表项";
            return false;
        }

        const std::wstring value = kBlockedDebugger;
        LONG rc = RegSetValueExW(key, L"Debugger", 0, REG_SZ,
                                 reinterpret_cast<const BYTE*>(value.c_str()),
                                 static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
        RegCloseKey(key);

        if (rc != ERROR_SUCCESS)
        {
            if (err) *err = L"无法设置 Debugger 值";
            return false;
        }
    }

    return true;
}

bool RegistryRemoveAll(AppState& app)
{
    for (size_t i = 0; i < app.cfg.targets.size(); ++i)
    {
        if (!app.cfg.targets[i].ban) continue;

        const std::wstring exeName = FileNameOf(app.cfg.targets[i].path);
        const std::wstring sub = std::wstring(kIfeoRoot) + L"\\" + exeName;
        const DWORD views[2] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };

        for (size_t v = 0; v < 2; ++v)
        {
            HKEY key = nullptr;
            if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, sub.c_str(), 0,
                              KEY_SET_VALUE | KEY_QUERY_VALUE | views[v], &key) != ERROR_SUCCESS)
            {
                continue;
            }

        wchar_t cur[1024];
        cur[0] = 0;
        DWORD size = static_cast<DWORD>(sizeof(cur));
        DWORD type = 0;
        if (RegQueryValueExW(key, L"Debugger", nullptr, &type,
                             reinterpret_cast<LPBYTE>(cur), &size) == ERROR_SUCCESS)
        {
            if (lstrcmpW(cur, kBlockedDebugger) == 0)
            {
                RegDeleteValueW(key, L"Debugger");
            }
        }
            RegCloseKey(key);
        }
    }
    return true;
}

/* ============================================================
   hosts
   ============================================================ */
static std::wstring HostsFilePath()
{
    return L"C:\\Windows\\System32\\drivers\\etc\\hosts";
}

static bool ReadWholeFileAnsi(const std::wstring& path, std::string& out)
{
    out.clear();
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;

    char buf[8192];
    DWORD got = 0;
    while (ReadFile(file, buf, static_cast<DWORD>(sizeof(buf)), &got, nullptr) && got > 0)
    {
        out.append(buf, got);
    }
    CloseHandle(file);

    if (out.size() >= 3 && out[0] == '\xEF' && out[1] == '\xBB' && out[2] == '\xBF')
    {
        out.erase(0, 3);
    }
    return true;
}

static bool WriteWholeFileAnsi(const std::wstring& path, const std::string& data)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                              nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;

    DWORD written = 0;
    BOOL ok = WriteFile(file, data.c_str(), static_cast<DWORD>(data.size()), &written, nullptr);
    CloseHandle(file);
    return ok != FALSE && written == static_cast<DWORD>(data.size());
}

static std::vector<std::string> SplitLines(const std::string& text)
{
    std::vector<std::string> lines;
    std::string cur;
    for (size_t i = 0; i < text.size(); ++i)
    {
        const char c = text[i];
        if (c == '\r') continue;
        if (c == '\n')
        {
            lines.push_back(cur);
            cur.clear();
        }
        else
        {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

static bool IsOurMarker(const std::string& line)
{
    return line.find("BaiqinAutomationMagicTool") != std::string::npos;
}

static std::vector<std::string> StripOurBlock(const std::vector<std::string>& lines)
{
    std::vector<std::string> out;
    bool inside = false;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        if (IsOurMarker(lines[i]))
        {
            inside = !inside;
            continue;
        }
        if (!inside) out.push_back(lines[i]);
    }
    return out;
}

bool HostsBackupTo(AppState& app, const std::wstring& dir, std::wstring* err)
{
    const std::wstring target = CombinePath(dir, L"hosts.bak");
    if (!CopyFileW(HostsFilePath().c_str(), target.c_str(), FALSE))
    {
        if (err) *err = L"hosts 备份失败";
        return false;
    }
    app.backupDir = dir;
    return true;
}

bool HostsWriteBlock(AppState& app)
{
    std::string raw;
    if (!ReadWholeFileAnsi(HostsFilePath(), raw))
    {
        raw.clear();
    }

    std::vector<std::string> lines = SplitLines(raw);
    lines = StripOurBlock(lines);

    std::string body;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        body += lines[i];
        body += "\r\n";
    }

    body += "# === BaiqinAutomationMagicTool BEGIN ===\r\n";
    for (size_t i = 0; i < app.cfg.domains.size(); ++i)
    {
        body += "0.0.0.0 ";
        body += WideToAnsi(app.cfg.domains[i]);
        body += "\r\n";
    }
    body += "# === BaiqinAutomationMagicTool END ===\r\n";

    if (!WriteWholeFileAnsi(HostsFilePath(), body))
    {
        LogPush(app, LV_ERR, L"hosts 写入失败，请确认以管理员身份运行");
        return false;
    }

    std::wstring out;
    DWORD ec = 0;
    RunProcess(CombinePath(SystemDir(), L"ipconfig.exe"), L"/flushdns", out, ec);
    return true;
}

bool HostsRemoveBlock(AppState& app)
{
    (void)app;

    std::string raw;
    if (!ReadWholeFileAnsi(HostsFilePath(), raw)) return false;

    std::vector<std::string> lines = StripOurBlock(SplitLines(raw));

    std::string body;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        if (lines[i].empty() && i + 1 == lines.size()) break;
        body += lines[i];
        body += "\r\n";
    }

    if (!WriteWholeFileAnsi(HostsFilePath(), body)) return false;

    std::wstring out;
    DWORD ec = 0;
    RunProcess(CombinePath(SystemDir(), L"ipconfig.exe"), L"/flushdns", out, ec);
    return true;
}

int HostsVerify(AppState& app)
{
    int blocked = 0;
    int checked = 0;

    for (size_t i = 0; i < app.cfg.domains.size() && checked < 5; ++i)
    {
        std::wstring out;
        DWORD ec = 0;
        std::wstring args = L"-n 1 -w 800 " + app.cfg.domains[i];
        RunProcess(CombinePath(SystemDir(), L"ping.exe"), args, out, ec);
        ++checked;
        if (ec != 0) ++blocked;
    }

    LogPush(app, blocked == checked ? LV_OK : LV_WARN,
            L"域名验证：" + FormatInt(blocked) + L"/" + FormatInt(checked) + L" 条已无法解析");
    return blocked;
}

/* 用 hosts 标记段判定拦截是否已生效：改一次文件比遍历上百条防火墙规则快得多 */
static bool DetectAppliedByHosts()
{
    std::string raw;
    if (!ReadWholeFileAnsi(HostsFilePath(), raw)) return false;
    return raw.find("BaiqinAutomationMagicTool BEGIN") != std::string::npos;
}

/* ============================================================
   备份目录
   ============================================================ */
static std::wstring EnsureBackupDir()
{
    const std::wstring base = CombinePath(ExeDirectory(), L"backup");
    CreateDirectoryW(base.c_str(), nullptr);

    const std::wstring dir = CombinePath(base, TimeStamp());
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

static void WriteManifest(const AppState& app, const std::wstring& dir)
{
    const std::wstring path = CombinePath(dir, L"manifest.ini");
    DeleteFileW(path.c_str());

    WritePrivateProfileStringW(L"General", L"Time", TimeStamp().c_str(), path.c_str());
    WritePrivateProfileStringW(L"General", L"Version", APP_VERSION, path.c_str());

    int ruleCount = 0;
    for (size_t i = 0; i < app.cfg.targets.size(); ++i)
    {
        if (!app.cfg.targets[i].net) continue;
        wchar_t key[32];
        swprintf_s(key, L"Rule%d", ruleCount);
        WritePrivateProfileStringW(L"Rules", key,
                                   FirewallRuleName(app.cfg.targets[i].path).c_str(), path.c_str());
        ++ruleCount;
    }
    WritePrivateProfileStringW(L"Rules", L"Count", FormatInt(ruleCount).c_str(), path.c_str());

    int ifeoCount = 0;
    for (size_t i = 0; i < app.cfg.targets.size(); ++i)
    {
        if (!app.cfg.targets[i].ban) continue;
        wchar_t key[32];
        swprintf_s(key, L"Exe%d", ifeoCount);
        WritePrivateProfileStringW(L"Ifeo", key,
                                   FileNameOf(app.cfg.targets[i].path).c_str(), path.c_str());
        ++ifeoCount;
    }
    WritePrivateProfileStringW(L"Ifeo", L"Count", FormatInt(ifeoCount).c_str(), path.c_str());
}

/* ============================================================
   UI：字体与绘制基础
   ============================================================ */
static HFONT MakeFont(int point, bool bold, const wchar_t* face)
{
    LOGFONTW lf{};
    lf.lfHeight = -MulDiv(point, g_dpi, 72);
    lf.lfWeight = bold ? FW_BOLD : FW_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lstrcpynW(lf.lfFaceName, face, 32);
    return CreateFontIndirectW(&lf);
}

static void InitFonts()
{
    const wchar_t* ui = L"Microsoft YaHei UI";
    g_font.brand     = MakeFont(11, true, L"Segoe UI");
    g_font.title     = MakeFont(10, true, ui);
    g_font.h2        = MakeFont(10, true, ui);
    g_font.body      = MakeFont(9, false, ui);
    g_font.bodyBold  = MakeFont(9, true, ui);
    g_font.fSmall     = MakeFont(8, false, ui);
    g_font.fSmallBold = MakeFont(8, true, ui);
    g_font.mono      = MakeFont(8, false, L"Consolas");
    g_font.big       = MakeFont(11, true, ui);
    g_font.icon      = MakeFont(8, true, ui);
}

static void FreeFonts()
{
    DeleteObject(g_font.brand);
    DeleteObject(g_font.title);
    DeleteObject(g_font.h2);
    DeleteObject(g_font.body);
    DeleteObject(g_font.bodyBold);
    DeleteObject(g_font.fSmall);
    DeleteObject(g_font.fSmallBold);
    DeleteObject(g_font.mono);
    DeleteObject(g_font.big);
    DeleteObject(g_font.icon);
}

static void FillSolid(HDC dc, const RECT& rc, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &rc, brush);
    DeleteObject(brush);
}

static void RoundBox(HDC dc, RECT rc, int radius, COLORREF fill, COLORREF border)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void DrawTextIn(HDC dc, const std::wstring& text, RECT rc, COLORREF color, HFONT font, UINT flags)
{
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), &rc, flags);
    SelectObject(dc, oldFont);
}

static void LineH(HDC dc, int x1, int x2, int y, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    RECT rc{ x1, y, x2, y + 1 };
    FillRect(dc, &rc, brush);
    DeleteObject(brush);
}

/* 命中区 */
struct HitArea
{
    RECT rc;
    int  id;
};

static std::vector<HitArea> g_hits;

enum HitId
{
    HIT_NONE       = 0,
    HIT_NAV0       = 100,
    HIT_SCAN       = 120,
    HIT_ADD        = 121,
    HIT_SELALL     = 122,
    HIT_ALLON      = 123,
    HIT_ALLOFF     = 124,
    HIT_CLEANFW    = 130,
    HIT_REGENFW    = 131,
    HIT_BACKUP     = 140,
    HIT_WRITEHOSTS = 141,
    HIT_REMOVEHOSTS= 142,
    HIT_VERIFYHOSTS= 143,
    HIT_SCANRESIDUE= 150,
    HIT_EXEC       = 160,
    HIT_RESTORE    = 161,
    HIT_SAVECFG    = 170,
    HIT_EXPTCFG    = 171,
    HIT_GOTOEXEC   = 172,
    HIT_EXPORTLOG  = 180,
    HIT_CLEARLOG   = 181,
    HIT_SEARCHBOX  = 190,
    HIT_TGTROW     = 1000,
    HIT_HOSTDEL    = 3000,
    HIT_SWTCH      = 4000
};

static void HitAdd(const RECT& rc, int id)
{
    HitArea area;
    area.rc = rc;
    area.id = id;
    g_hits.push_back(area);
}

static int HitTest(POINT pt)
{
    for (size_t i = g_hits.size(); i > 0; --i)
    {
        if (PtInRect(&g_hits[i - 1].rc, pt) != FALSE) return g_hits[i - 1].id;
    }
    return HIT_NONE;
}

/* ============================================================
   UI：布局
   ============================================================ */
struct Metrics
{
    RECT rcClient;
    RECT rcTitle;
    RECT rcStatus;
    RECT rcMain;
    RECT rcNav;
    RECT rcContent;
    RECT rcFooter;
    int  navItemH;
    int  rowH;
};

static Metrics GetMetrics(HWND hwnd)
{
    Metrics m{};
    GetClientRect(hwnd, &m.rcClient);

    m.rcTitle.left = 0;
    m.rcTitle.top = 0;
    m.rcTitle.right = m.rcClient.right;
    m.rcTitle.bottom = S(52);

    m.rcStatus.left = S(18);
    m.rcStatus.top = m.rcTitle.bottom;
    m.rcStatus.right = m.rcClient.right - S(18);
    m.rcStatus.bottom = m.rcTitle.bottom + S(74);

    m.rcFooter.left = 0;
    m.rcFooter.right = m.rcClient.right;
    m.rcFooter.bottom = m.rcClient.bottom;
    m.rcFooter.top = m.rcClient.bottom - S(56);

    m.rcMain.left = S(18);
    m.rcMain.top = m.rcStatus.bottom + S(4);
    m.rcMain.right = m.rcClient.right - S(18);
    m.rcMain.bottom = m.rcFooter.top - S(4);

    m.rcNav = m.rcMain;
    m.rcNav.right = m.rcMain.left + S(158);

    m.rcContent.left = m.rcNav.right + S(12);
    m.rcContent.top = m.rcMain.top;
    m.rcContent.right = m.rcMain.right;
    m.rcContent.bottom = m.rcMain.bottom;

    m.navItemH = S(36);
    m.rowH = S(42);
    return m;
}

/* ============================================================
   UI：通用控件
   ============================================================ */
static void DrawButton(HDC dc, RECT rc, const std::wstring& label, int style, int id,
                       const AppState& app, HFONT font)
{
    const bool hot = (app.hoverId == id);
    COLORREF fill = CLR_CARD;
    COLORREF border = CLR_LINE2;
    COLORREF text = CLR_TEXT2;

    if (style == 1)
    {
        fill = hot ? RGB(29, 84, 214) : CLR_PRIMARY;
        border = RGB(29, 79, 208);
        text = RGB(255, 255, 255);
    }
    else if (style == 2)
    {
        fill = hot ? CLR_DANGERSOFT : CLR_CARD;
        border = RGB(239, 199, 203);
        text = CLR_DANGER;
    }
    else if (style == 3)
    {
        fill = hot ? RGB(240, 244, 250) : CLR_SOFT;
        border = CLR_LINE;
        text = CLR_TEXT2;
    }
    else
    {
        fill = hot ? RGB(252, 253, 255) : CLR_CARD;
        border = hot ? RGB(188, 200, 219) : CLR_LINE2;
        text = hot ? CLR_TEXT : CLR_TEXT2;
    }

    RoundBox(dc, rc, S(6), fill, border);
    DrawTextIn(dc, label, rc, text, font, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    HitAdd(rc, id);
}

static void DrawSwitch(HDC dc, RECT rc, bool on, bool danger, int id)
{
    const int h = rc.bottom - rc.top;

    COLORREF track = RGB(216, 223, 234);
    if (on) track = danger ? CLR_DANGER : CLR_PRIMARY;

    RoundBox(dc, rc, h / 2, track, track);

    const int knob = h - S(4);
    const int cx = on ? (rc.right - S(2) - knob) : (rc.left + S(2));
    RECT rk{ cx, rc.top + S(2), cx + knob, rc.top + S(2) + knob };
    RoundBox(dc, rk, knob / 2, RGB(255, 255, 255), RGB(255, 255, 255));

    HitAdd(rc, id);
}

static void DrawCheckBox(HDC dc, RECT rc, bool on, int id)
{
    RoundBox(dc, rc, S(3), on ? CLR_PRIMARY : CLR_CARD, on ? CLR_PRIMARY : CLR_LINE2);

    if (on)
    {
        const int cx = (rc.left + rc.right) / 2;
        const int cy = (rc.top + rc.bottom) / 2;
        HPEN pen = CreatePen(PS_SOLID, S(2), RGB(255, 255, 255));
        HGDIOBJ oldPen = SelectObject(dc, pen);
        MoveToEx(dc, cx - S(4), cy, nullptr);
        LineTo(dc, cx - S(1), cy + S(3));
        LineTo(dc, cx + S(5), cy - S(4));
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }

    HitAdd(rc, id);
}

static void DrawTag(HDC dc, RECT rc, const std::wstring& text, COLORREF fg, COLORREF bg, HFONT font)
{
    RoundBox(dc, rc, S(4), bg, bg);
    DrawTextIn(dc, text, rc, fg, font, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

/* ============================================================
   UI：视图绘制
   ============================================================ */
static const wchar_t* kViewNames[6] = {
    L"目标管理", L"防火墙规则", L"hosts 加固", L"注册表策略", L"一键操作", L"运行日志"
};

static std::vector<int> FilteredTargets(const AppState& app)
{
    std::vector<int> idx;
    const std::wstring q = LowerCase(app.searchText);

    for (size_t i = 0; i < app.cfg.targets.size(); ++i)
    {
        if (q.empty())
        {
            idx.push_back(static_cast<int>(i));
            continue;
        }
        if (LowerCase(app.cfg.targets[i].name).find(q) != std::wstring::npos
            || LowerCase(app.cfg.targets[i].path).find(q) != std::wstring::npos)
        {
            idx.push_back(static_cast<int>(i));
        }
    }
    return idx;
}

static int CountSelected(const AppConfig& cfg)
{
    int n = 0;
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        if (cfg.targets[i].net) ++n;
    }
    return n;
}

static int CountBanned(const AppConfig& cfg)
{
    int n = 0;
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        if (cfg.targets[i].ban) ++n;
    }
    return n;
}

/* 已勾选且已解析的「唯一路径」数：这才是真实会生成的规则条数 */
static int CountUniqueNet(const AppConfig& cfg)
{
    std::map<std::wstring, bool> uniq;
    for (size_t i = 0; i < cfg.targets.size(); ++i)
    {
        const TargetItem& t = cfg.targets[i];
        if (!t.net || !t.resolved) continue;
        uniq[LowerCase(t.path)] = true;
    }
    return static_cast<int>(uniq.size());
}

static void DrawStatusCards(HDC dc, const Metrics& m, const AppState& app)
{
    const int gap = S(10);
    const int total = m.rcStatus.right - m.rcStatus.left;
    const int cardW = (total - gap * 3) / 4;
    const int top = m.rcStatus.top + S(4);
    const int bottom = m.rcStatus.bottom - S(10);

    struct Item
    {
        std::wstring label;
        std::wstring value;
        COLORREF   accent;
        COLORREF   accentSoft;
    };

    Item items[4];
    items[0].label = L"防火墙状态";
    items[0].value = app.applied
        ? L"已生效 · 3 配置"
        : (app.cfg.ensureFirewall ? L"已配置 · 3 配置" : L"未配置");
    items[0].accent = CLR_PRIMARY;
    items[0].accentSoft = CLR_PRIMSOFT;

    items[1].label = L"禁止启动";
    items[1].value = FormatInt(CountBanned(app.cfg)) + (app.applied ? L" 个已生效" : L" 个已配置");
    items[1].accent = CLR_DANGER;
    items[1].accentSoft = CLR_DANGERSOFT;

    items[2].label = L"hosts 屏蔽";
    items[2].value = FormatInt(static_cast<int>(app.cfg.domains.size()))
        + (app.applied ? L" 条已屏蔽" : L" 条已配置");
    items[2].accent = CLR_OK;
    items[2].accentSoft = CLR_OKSOFT;

    items[3].label = L"防火墙规则";
    items[3].value = FormatInt(CountUniqueNet(app.cfg) * (app.cfg.blockInbound ? 2 : 1))
        + (app.applied ? L" 条已生效" : L" 条待生成");
    items[3].accent = RGB(109, 74, 224);
    items[3].accentSoft = RGB(237, 233, 254);

    for (int i = 0; i < 4; ++i)
    {
        RECT card{ m.rcStatus.left + i * (cardW + gap), top,
                   m.rcStatus.left + i * (cardW + gap) + cardW, bottom };
        RoundBox(dc, card, S(9), CLR_SOFT, CLR_LINE);

        RECT icon{ card.left + S(11), card.top + S(11), card.left + S(42), card.top + S(42) };
        RoundBox(dc, icon, S(8), items[i].accentSoft, items[i].accentSoft);
        DrawTextIn(dc, L"●", icon, items[i].accent, g_font.icon,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        RECT lbl{ icon.right + S(6), card.top + S(9), card.right - S(8), card.top + S(27) };
        DrawTextIn(dc, items[i].label, lbl, CLR_TEXT3, g_font.fSmall,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        RECT val{ icon.right + S(6), card.top + S(26), card.right - S(8), card.top + S(50) };
        DrawTextIn(dc, items[i].value, val, CLR_TEXT, g_font.bodyBold,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}

static void DrawNav(HDC dc, const Metrics& m, const AppState& app)
{
    for (int i = 0; i < 6; ++i)
    {
        const int y = m.rcNav.top + S(4) + i * (m.navItemH + S(3));
        RECT rc{ m.rcNav.left, y, m.rcNav.right, y + m.navItemH };

        const bool active = (app.view == i);
        const bool hot = (app.hoverId == HIT_NAV0 + i);

        if (active)
        {
            RoundBox(dc, rc, S(6), CLR_PRIMSOFT, RGB(214, 227, 251));
        }
        else if (hot)
        {
            RoundBox(dc, rc, S(6), CLR_HOVER, CLR_HOVER);
        }

        RECT textRc = rc;
        textRc.left += S(13);
        DrawTextIn(dc, kViewNames[i], textRc,
                   active ? CLR_PRIMARY : CLR_TEXT2,
                   active ? g_font.bodyBold : g_font.body,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        HitAdd(rc, HIT_NAV0 + i);
    }
}

static void DrawTitleBar(HDC dc, const Metrics& m, const AppState& app)
{
    (void)app;

    FillSolid(dc, m.rcTitle, CLR_CARD);

    RECT brand{ S(18), S(13), S(18) + S(26), S(13) + S(26) };
    RoundBox(dc, brand, S(6), CLR_PRIMARY, CLR_PRIMARY);
    DrawTextIn(dc, L"BA", brand, RGB(255, 255, 255), g_font.brand,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT title{ brand.right + S(10), m.rcTitle.top, brand.right + S(230), m.rcTitle.bottom };
    DrawTextIn(dc, APP_TITLE, title, CLR_TEXT, g_font.title,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT ver{ brand.right + S(236), m.rcTitle.top, brand.right + S(300), m.rcTitle.bottom };
    DrawTextIn(dc, std::wstring(L"v") + APP_VERSION, ver, CLR_TEXT3, g_font.fSmall,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const bool elevated = IsProcessElevated();
    RECT admin{ m.rcTitle.right - S(150), S(14), m.rcTitle.right - S(96), S(14) + S(22) };
    DrawTag(dc, admin, elevated ? L"管理员" : L"非管理员",
            elevated ? CLR_WARN : CLR_DANGER,
            elevated ? CLR_WARNSOFT : CLR_DANGERSOFT, g_font.fSmall);

    LineH(dc, 0, m.rcTitle.right, m.rcTitle.bottom - 1, CLR_LINE);
}

static void DrawFooter(HDC dc, const Metrics& m, const AppState& app)
{
    FillSolid(dc, m.rcFooter, CLR_SOFT);
    LineH(dc, 0, m.rcFooter.right, m.rcFooter.top, CLR_LINE);

    RECT dot{ S(18), m.rcFooter.top + S(25), S(18) + S(7), m.rcFooter.top + S(25) + S(7) };
    RoundBox(dc, dot, S(3), CLR_OK, CLR_OK);

    std::wstring status = L"配置就绪 · " + FormatInt(CountSelected(app.cfg)) + L" 个程序 / "
        + FormatInt(static_cast<int>(app.cfg.domains.size())) + L" 条域名";
    if (!app.statusText.empty()) status = app.statusText;

    RECT st{ dot.right + S(8), m.rcFooter.top, m.rcFooter.right - S(330), m.rcFooter.bottom };
    DrawTextIn(dc, status, st, CLR_TEXT3, g_font.fSmall,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    const int btnH = S(28);
    const int y = m.rcFooter.top + (S(56) - btnH) / 2;
    int x = m.rcFooter.right - S(18) - S(90);

    RECT goExec{ x, y, x + S(90), y + btnH };
    DrawButton(dc, goExec, L"去执行", 1, HIT_GOTOEXEC, app, g_font.fSmallBold);

    x -= S(8) + S(86);
    RECT expCfg{ x, y, x + S(86), y + btnH };
    DrawButton(dc, expCfg, L"导出配置", 0, HIT_EXPTCFG, app, g_font.fSmall);

    x -= S(8) + S(86);
    RECT saveCfg{ x, y, x + S(86), y + btnH };
    DrawButton(dc, saveCfg, L"保存配置", 0, HIT_SAVECFG, app, g_font.fSmall);
}

/* ---------- 视图：目标管理 ---------- */
static void DrawViewTargets(HDC dc, const Metrics& m, const AppState& app)
{
    const RECT c = m.rcContent;

    RECT hTitle{ c.left, c.top + S(2), c.left + S(300), c.top + S(24) };
    DrawTextIn(dc, L"目标进程管理", hTitle, CLR_TEXT, g_font.big,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int resolvedCount = CountResolved(app.cfg);
    const int totalCount = static_cast<int>(app.cfg.targets.size());
    const bool hasMiss = resolvedCount < totalCount;

    RECT hSub{ c.left, c.top + S(24), c.right - S(320), c.top + S(44) };
    const std::wstring subText = app.resolveSummary.empty()
        ? std::wstring(L"勾选需要管控的程序，右侧两个开关分别对应防火墙禁联网与禁止进程启动")
        : app.resolveSummary;
    DrawTextIn(dc, subText, hSub, hasMiss ? CLR_WARN : CLR_TEXT3, g_font.fSmall,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    const int btnH = S(30);
    const int by = c.top + S(4);

    int bx = c.right - S(96);
    RECT addBtn{ bx, by, bx + S(96), by + btnH };
    DrawButton(dc, addBtn, L"+ 添加程序", 1, HIT_ADD, app, g_font.fSmall);

    bx -= S(8) + S(88);
    RECT scanBtn{ bx, by, bx + S(88), by + btnH };
    DrawButton(dc, scanBtn, L"扫描本机", 0, HIT_SCAN, app, g_font.fSmall);

    bx -= S(8) + S(200);
    RECT search{ bx, by, bx + S(200), by + btnH };
    RoundBox(dc, search, S(6), CLR_CARD, CLR_LINE2);

    RECT searchText = search;
    searchText.left += S(9);
    if (app.searchText.empty())
    {
        DrawTextIn(dc, L"搜索进程名或路径…", searchText, CLR_TEXT3, g_font.fSmall,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    else
    {
        DrawTextIn(dc, app.searchText, searchText, CLR_TEXT, g_font.fSmall,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    if (app.searchFocus)
    {
        HPEN pen = CreatePen(PS_SOLID, 1, CLR_PRIMARY);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        HBRUSH nullBrush = reinterpret_cast<HBRUSH>(GetStockObject(NULL_BRUSH));
        HGDIOBJ oldBrush = SelectObject(dc, nullBrush);
        RoundRect(dc, search.left, search.top, search.right, search.bottom, S(12), S(12));
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }
    HitAdd(search, HIT_SEARCHBOX);

    /* 面板 */
    const int panelTop = c.top + S(52);
    RECT panel{ c.left, panelTop, c.right, c.bottom };
    RoundBox(dc, panel, S(9), CLR_CARD, CLR_LINE);

    /* 工具条 */
    RECT tbar{ panel.left + 1, panel.top + 1, panel.right - 1, panel.top + S(36) };
    FillSolid(dc, tbar, CLR_SOFT);
    LineH(dc, tbar.left, tbar.right, tbar.bottom - 1, CLR_LINE);

    RECT chkAll{ tbar.left + S(12), tbar.top + S(10), tbar.left + S(12) + S(15), tbar.top + S(10) + S(15) };
    const bool allOn = !app.cfg.targets.empty()
        && CountSelected(app.cfg) == static_cast<int>(app.cfg.targets.size());
    DrawCheckBox(dc, chkAll, allOn, HIT_SELALL);

    RECT chkLbl{ chkAll.right + S(6), tbar.top, chkAll.right + S(56), tbar.bottom };
    DrawTextIn(dc, L"全选", chkLbl, CLR_TEXT2, g_font.fSmall,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int smallH = S(24);
    int sx = chkLbl.right + S(14);
    RECT onBtn{ sx, tbar.top + S(6), sx + S(70), tbar.top + S(6) + smallH };
    DrawButton(dc, onBtn, L"全部开启", 3, HIT_ALLON, app, g_font.fSmall);

    sx = onBtn.right + S(8);
    RECT offBtn{ sx, tbar.top + S(6), sx + S(70), tbar.top + S(6) + smallH };
    DrawButton(dc, offBtn, L"全部关闭", 3, HIT_ALLOFF, app, g_font.fSmall);

    std::wstring cnt = L"已选 " + FormatInt(CountSelected(app.cfg)) + L" / "
        + FormatInt(static_cast<int>(app.cfg.targets.size())) + L" 个程序";
    RECT cntRc{ tbar.right - S(200), tbar.top, tbar.right - S(12), tbar.bottom };
    DrawTextIn(dc, cnt, cntRc, CLR_TEXT3, g_font.fSmall,
               DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    /* 表头 */
    RECT head{ panel.left + 1, tbar.bottom, panel.right - 1, tbar.bottom + S(30) };
    FillSolid(dc, head, RGB(252, 253, 255));
    LineH(dc, head.left, head.right, head.bottom - 1, CLR_LINE);

    const int padX = S(12);
    const int colCheck = S(34);
    const int colName = S(170);
    const int colTagW = S(76);
    const int colSw = S(84);
    const int gap = S(8);

    const int listLeft = head.left;
    const int listRight = head.right;

    const int xName = listLeft + padX + colCheck + gap;
    const int xPath = xName + colName + gap;
    int pathW = listRight - listLeft - padX * 2 - colCheck - colName - colTagW - colSw * 2 - gap * 5;
    if (pathW > S(420)) pathW = S(420);
    if (pathW < S(140)) pathW = S(140);
    const int xTag = xPath + pathW + gap;
    const int xNet = xTag + colTagW + gap;
    const int xBan = xNet + colSw + gap;

    RECT hName{ xName, head.top, xPath, head.bottom };
    DrawTextIn(dc, L"进程名", hName, CLR_TEXT3, g_font.fSmallBold, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hPath{ xPath, head.top, xTag - S(4), head.bottom };
    DrawTextIn(dc, L"安装路径", hPath, CLR_TEXT3, g_font.fSmallBold, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hTag{ xTag, head.top, xTag + colTagW, head.bottom };
    DrawTextIn(dc, L"类别", hTag, CLR_TEXT3, g_font.fSmallBold, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hNet{ xNet, head.top, xNet + colSw, head.bottom };
    DrawTextIn(dc, L"禁联网", hNet, CLR_TEXT3, g_font.fSmallBold, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT hBan{ xBan, head.top, xBan + colSw, head.bottom };
    DrawTextIn(dc, L"禁启动", hBan, CLR_TEXT3, g_font.fSmallBold, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    /* 行 */
    const int listTop = head.bottom;
    const int listBottom = panel.bottom - 1;

    std::vector<int> filtered = FilteredTargets(app);
    const int total = static_cast<int>(filtered.size()) * m.rowH;
    const int viewH = listBottom - listTop;
    const int maxScroll = (total > viewH) ? (total - viewH) : 0;

    int scroll = app.scrollTargets;
    if (scroll > maxScroll) scroll = maxScroll;
    if (scroll < 0) scroll = 0;

    HRGN clip = CreateRectRgn(listLeft + 1, listTop, listRight - 1, listBottom);
    SelectClipRgn(dc, clip);

    const int firstIndex = (m.rowH > 0) ? (scroll / m.rowH) : 0;

    for (size_t fi = static_cast<size_t>(firstIndex); fi < filtered.size(); ++fi)
    {
        const int rowY = listTop + static_cast<int>(fi) * m.rowH - scroll;
        if (rowY >= listBottom) break;

        const int idx = filtered[fi];
        const TargetItem& t = app.cfg.targets[static_cast<size_t>(idx)];

        RECT row{ listLeft + 1, rowY, listRight - 1, rowY + m.rowH };
        if (app.hoverId == HIT_TGTROW + idx * 4)
        {
            FillSolid(dc, row, RGB(250, 252, 255));
        }
        LineH(dc, row.left, row.right, row.bottom - 1, RGB(240, 243, 248));

        RECT cb{ listLeft + padX, rowY + (m.rowH - S(15)) / 2,
                 listLeft + padX + S(15), rowY + (m.rowH - S(15)) / 2 + S(15) };
        DrawCheckBox(dc, cb, t.net, HIT_TGTROW + idx * 4);

        RECT nm{ xName, rowY, xPath - S(4), rowY + m.rowH };
        DrawTextIn(dc, t.name, nm, CLR_TEXT, g_font.bodyBold,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        RECT pt{ xPath, rowY, xTag - S(4), rowY + m.rowH };
        if (t.resolved)
        {
            DrawTextIn(dc, t.path, pt, CLR_TEXT3, g_font.mono,
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_PATH_ELLIPSIS);
        }
        else
        {
            DrawTextIn(dc, L"未解析 · 点「扫描本机」重试", pt, CLR_WARN, g_font.fSmall,
                       DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }

        const wchar_t* tagText = L"后台服务";
        switch (t.kind)
        {
        case TargetKind::Main: tagText = L"主体"; break;
        case TargetKind::Core: tagText = L"核心授权"; break;
        case TargetKind::Ui:   tagText = L"UXP 渲染"; break;
        default: break;
        }

        RECT tag{ xTag, rowY + (m.rowH - S(18)) / 2, xTag + S(58), rowY + (m.rowH - S(18)) / 2 + S(18) };
        DrawTag(dc, tag, tagText, CLR_KIND[static_cast<int>(t.kind)], RGB(245, 247, 251), g_font.fSmall);

        RECT sw1{ xNet + (colSw - S(34)) / 2, rowY + (m.rowH - S(18)) / 2,
                  xNet + (colSw - S(34)) / 2 + S(34), rowY + (m.rowH - S(18)) / 2 + S(18) };
        DrawSwitch(dc, sw1, t.net, false, HIT_TGTROW + idx * 4 + 1);

        RECT sw2{ xBan + (colSw - S(34)) / 2, rowY + (m.rowH - S(18)) / 2,
                  xBan + (colSw - S(34)) / 2 + S(34), rowY + (m.rowH - S(18)) / 2 + S(18) };
        DrawSwitch(dc, sw2, t.ban, true, HIT_TGTROW + idx * 4 + 2);

        HitAdd(row, HIT_TGTROW + idx * 4);
    }

    SelectClipRgn(dc, nullptr);
    DeleteObject(clip);

    if (filtered.empty())
    {
        RECT empty{ panel.left, listTop + S(40), panel.right, listTop + S(70) };
        DrawTextIn(dc, L"没有匹配的程序，点击「扫描本机」重新发现", empty, CLR_TEXT3,
                   g_font.body, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

/* ---------- 视图：防火墙 ---------- */
static void DrawViewFirewall(HDC dc, const Metrics& m, const AppState& app)
{
    const RECT c = m.rcContent;

    RECT hTitle{ c.left, c.top + S(2), c.left + S(300), c.top + S(24) };
    DrawTextIn(dc, L"防火墙规则", hTitle, CLR_TEXT, g_font.big,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hSub{ c.left, c.top + S(24), c.right - S(230), c.top + S(44) };
    DrawTextIn(dc, L"按程序绝对路径精确阻断出站与入站，同时写入持久化与运行时两个存储",
               hSub, CLR_TEXT3, g_font.fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int btnH = S(30);
    const int by = c.top + S(4);

    int bx = c.right - S(112);
    RECT regen{ bx, by, bx + S(112), by + btnH };
    DrawButton(dc, regen, L"重新生成规则", 1, HIT_REGENFW, app, g_font.fSmall);

    bx -= S(8) + S(92);
    RECT clean{ bx, by, bx + S(92), by + btnH };
    DrawButton(dc, clean, L"清理旧规则", 0, HIT_CLEANFW, app, g_font.fSmall);

    const int panelTop = c.top + S(52);
    const int leftW = S(320);

    RECT leftCol{ c.left, panelTop, c.left + leftW, c.bottom };

    /* 阻断策略卡 */
    RECT card1{ leftCol.left, leftCol.top, leftCol.right, leftCol.top + S(150) };
    RoundBox(dc, card1, S(9), CLR_CARD, CLR_LINE);

    RECT c1t{ card1.left + S(13), card1.top + S(10), card1.right - S(13), card1.top + S(30) };
    DrawTextIn(dc, L"阻断策略", c1t, CLR_TEXT, g_font.bodyBold,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    struct Row
    {
        std::wstring title;
        std::wstring sub;
        bool on;
        int  id;
    };

    Row rows[3];
    rows[0].title = L"出站连接";
    rows[0].sub = L"阻止程序主动连外网（关键）";
    rows[0].on = app.cfg.blockOutbound;
    rows[0].id = HIT_SWTCH + 0;

    rows[1].title = L"入站连接";
    rows[1].sub = L"阻止外部主动连入该程序";
    rows[1].on = app.cfg.blockInbound;
    rows[1].id = HIT_SWTCH + 1;

    rows[2].title = L"写入持久化存储";
    rows[2].sub = L"重启系统后规则仍然生效";
    rows[2].on = app.cfg.persistentStore;
    rows[2].id = HIT_SWTCH + 2;

    for (int i = 0; i < 3; ++i)
    {
        const int y = card1.top + S(38) + i * S(37);

        RECT titleRc{ card1.left + S(13), y, card1.right - S(60), y + S(18) };
        DrawTextIn(dc, rows[i].title, titleRc, CLR_TEXT, g_font.body,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        RECT subRc{ card1.left + S(13), y + S(16), card1.right - S(60), y + S(32) };
        DrawTextIn(dc, rows[i].sub, subRc, CLR_TEXT3, g_font.fSmall,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        RECT sw{ card1.right - S(13) - S(34), y + S(4),
                 card1.right - S(13), y + S(4) + S(18) };
        DrawSwitch(dc, sw, rows[i].on, false, rows[i].id);
    }

    /* 网络配置文件卡 */
    RECT card2{ leftCol.left, card1.bottom + S(10), leftCol.right, card1.bottom + S(10) + S(132) };
    RoundBox(dc, card2, S(9), CLR_CARD, CLR_LINE);

    RECT c2t{ card2.left + S(13), card2.top + S(10), card2.right - S(13), card2.top + S(30) };
    DrawTextIn(dc, L"网络配置文件", c2t, CLR_TEXT, g_font.bodyBold,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const wchar_t* pills[3] = { L"域", L"专用", L"公用" };
    int px = card2.left + S(13);
    for (int i = 0; i < 3; ++i)
    {
        RECT pill{ px, card2.top + S(38), px + S(56), card2.top + S(38) + S(26) };
        const bool active = (i == 2);
        RoundBox(dc, pill, S(5), active ? CLR_PRIMSOFT : CLR_CARD,
                 active ? RGB(199, 217, 248) : CLR_LINE2);
        DrawTextIn(dc, pills[i], pill, active ? CLR_PRIMARY : CLR_TEXT2, g_font.fSmall,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        px += S(56) + S(6);
    }

    RECT warn{ card2.left + S(13), card2.top + S(72), card2.right - S(13), card2.bottom - S(10) };
    RoundBox(dc, warn, S(7), CLR_WARNSOFT, RGB(243, 223, 187));

    RECT warnText = warn;
    warnText.left += S(9);
    warnText.right -= S(9);
    DrawTextIn(dc, L"若当前网络为「公用」而公用配置文件的防火墙被关闭，所有规则都会失效。执行前会自动检测并开启。",
               warnText, RGB(138, 90, 6), g_font.fSmall, DT_LEFT | DT_VCENTER | DT_WORDBREAK);

    /* 右列：规则预览 */
    RECT rightPanel{ leftCol.right + S(10), panelTop, c.right, c.bottom };
    RoundBox(dc, rightPanel, S(9), CLR_CARD, CLR_LINE);

    RECT rpHead{ rightPanel.left + 1, rightPanel.top + 1, rightPanel.right - 1, rightPanel.top + S(34) };
    FillSolid(dc, rpHead, CLR_SOFT);
    LineH(dc, rpHead.left, rpHead.right, rpHead.bottom - 1, CLR_LINE);

    RECT rpTitle{ rpHead.left + S(13), rpHead.top, rpHead.left + S(120), rpHead.bottom };
    DrawTextIn(dc, L"规则预览", rpTitle, CLR_TEXT, g_font.bodyBold,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    std::wstring rpInfo = L"共 " + FormatInt(CountSelected(app.cfg) * (app.cfg.blockInbound ? 2 : 1))
        + L" 条 · 前缀 Block-BAMT-";
    RECT rpCnt{ rpHead.left + S(90), rpHead.top, rpHead.right - S(13), rpHead.bottom };
    DrawTextIn(dc, rpInfo, rpCnt, CLR_TEXT3, g_font.fSmall,
               DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    int y = rpHead.bottom + S(6);
    for (size_t i = 0; i < app.cfg.targets.size(); ++i)
    {
        if (y + S(32) > rightPanel.bottom - S(4)) break;
        if (!app.cfg.targets[i].net) continue;

        const TargetItem& t = app.cfg.targets[i];
        RECT row{ rightPanel.left + S(13), y, rightPanel.right - S(13), y + S(32) };

        DrawTextIn(dc, FirewallRuleName(t.path), row, CLR_TEXT, g_font.mono,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        RECT badge{ rightPanel.right - S(13) - S(74), y + S(7),
                    rightPanel.right - S(13), y + S(7) + S(18) };
        DrawTag(dc, badge, app.cfg.blockInbound ? L"出站+入站" : L"出站阻断",
                CLR_DANGER, CLR_DANGERSOFT, g_font.fSmall);

        LineH(dc, row.left, row.right, row.bottom - 1, RGB(240, 243, 248));
        y += S(32);
    }
}

/* ---------- 视图：hosts ---------- */
static void DrawViewHosts(HDC dc, const Metrics& m, const AppState& app)
{
    const RECT c = m.rcContent;

    RECT hTitle{ c.left, c.top + S(2), c.left + S(300), c.top + S(24) };
    DrawTextIn(dc, L"hosts 加固", hTitle, CLR_TEXT, g_font.big,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hSub{ c.left, c.top + S(24), c.right - S(320), c.top + S(44) };
    DrawTextIn(dc, L"把授权校验域名指向 0.0.0.0，保留原有内容并用标记段包裹，可一键移除",
               hSub, CLR_TEXT3, g_font.fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int btnH = S(30);
    const int by = c.top + S(4);

    int bx = c.right - S(88);
    RECT removeBtn{ bx, by, bx + S(88), by + btnH };
    DrawButton(dc, removeBtn, L"移除屏蔽", 2, HIT_REMOVEHOSTS, app, g_font.fSmall);

    bx -= S(8) + S(88);
    RECT writeBtn{ bx, by, bx + S(88), by + btnH };
    DrawButton(dc, writeBtn, L"写入屏蔽", 1, HIT_WRITEHOSTS, app, g_font.fSmall);

    bx -= S(8) + S(84);
    RECT backupBtn{ bx, by, bx + S(84), by + btnH };
    DrawButton(dc, backupBtn, L"备份现有", 0, HIT_BACKUP, app, g_font.fSmall);

    bx -= S(8) + S(84);
    RECT verifyBtn{ bx, by, bx + S(84), by + btnH };
    DrawButton(dc, verifyBtn, L"验证解析", 0, HIT_VERIFYHOSTS, app, g_font.fSmall);

    /* 提示条 */
    RECT tip{ c.left, c.top + S(52), c.right, c.top + S(52) + S(34) };
    RoundBox(dc, tip, S(7), CLR_OKSOFT, RGB(196, 233, 216));

    RECT tipText = tip;
    tipText.left += S(11);
    DrawTextIn(dc, L"hosts 必须是无 BOM 的文本；带 BOM 会导致整份文件不被解析。验证一律用 ping，nslookup 不读 hosts。",
               tipText, RGB(11, 122, 85), g_font.fSmall,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    /* 文件框 */
    RECT box{ c.left, tip.bottom + S(10), c.right, c.bottom };
    RoundBox(dc, box, S(9), CLR_CARD, CLR_LINE);

    RECT head{ box.left + 1, box.top + 1, box.right - 1, box.top + S(34) };
    FillSolid(dc, head, CLR_SOFT);
    LineH(dc, head.left, head.right, head.bottom - 1, CLR_LINE);

    RECT fname{ head.left + S(12), head.top, head.left + S(380), head.bottom };
    DrawTextIn(dc, HostsFilePath(), fname, CLR_TEXT2, g_font.mono,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_PATH_ELLIPSIS);

    const wchar_t* flags[2] = { L"编码 ANSI", L"已备份" };
    int fx = head.right - S(12);
    for (int i = 1; i >= 0; --i)
    {
        RECT flag{ fx - S(64), head.top + S(8), fx, head.top + S(8) + S(18) };
        DrawTag(dc, flag, flags[i], CLR_OK, CLR_OKSOFT, g_font.fSmall);
        fx -= S(64) + S(6);
    }

    /* 域名列表 */
    const int lineH = S(26);
    const int listTop = head.bottom;
    const int listBottom = box.bottom - 1;
    const int viewH = listBottom - listTop;
    const int total = static_cast<int>(app.cfg.domains.size()) * lineH;
    const int maxScroll = (total > viewH) ? (total - viewH) : 0;

    int scroll = app.scrollHosts;
    if (scroll > maxScroll) scroll = maxScroll;
    if (scroll < 0) scroll = 0;

    HRGN clip = CreateRectRgn(box.left + 1, listTop, box.right - 1, listBottom);
    SelectClipRgn(dc, clip);

    const int firstIndex = (lineH > 0) ? (scroll / lineH) : 0;

    for (size_t i = static_cast<size_t>(firstIndex); i < app.cfg.domains.size(); ++i)
    {
        const int yy = listTop + static_cast<int>(i) * lineH - scroll;
        if (yy >= listBottom) break;

        RECT ip{ box.left + S(13), yy, box.left + S(13) + S(56), yy + lineH };
        DrawTextIn(dc, L"0.0.0.0", ip, CLR_TEXT3, g_font.mono,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        RECT dom{ box.left + S(70), yy, box.right - S(50), yy + lineH };
        DrawTextIn(dc, app.cfg.domains[i], dom, CLR_TEXT2, g_font.mono,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        RECT del{ box.right - S(38), yy + S(4), box.right - S(20), yy + S(4) + S(18) };
        DrawTextIn(dc, L"✕", del, RGB(195, 204, 218), g_font.fSmall,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        HitAdd(del, HIT_HOSTDEL + static_cast<int>(i));
    }

    SelectClipRgn(dc, nullptr);
    DeleteObject(clip);
}

/* ---------- 视图：注册表 ---------- */
struct RegCard
{
    std::wstring title;
    std::wstring key;
    std::wstring note;
    std::wstring status;
    COLORREF     statusFg;
    COLORREF     statusBg;
};

static void DrawViewRegistry(HDC dc, const Metrics& m, const AppState& app)
{
    const RECT c = m.rcContent;

    RECT hTitle{ c.left, c.top + S(2), c.left + S(300), c.top + S(24) };
    DrawTextIn(dc, L"注册表策略", hTitle, CLR_TEXT, g_font.big,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hSub{ c.left, c.top + S(24), c.right - S(120), c.top + S(44) };
    DrawTextIn(dc, L"用 IFEO 重定向禁止进程启动，家庭版与专业版通用；同时可清理本地「未授权」标记",
               hSub, CLR_TEXT3, g_font.fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int btnH = S(30);
    const int by = c.top + S(4);
    RECT scanBtn{ c.right - S(96), by, c.right, by + btnH };
    DrawButton(dc, scanBtn, L"扫描残留", 0, HIT_SCANRESIDUE, app, g_font.fSmall);

    RegCard cards[6];

    cards[0].title = L"禁止进程启动（IFEO）";
    cards[0].key = L"HKLM\\...\\Image File Execution Options\\<exe>\r\nDebugger 指向不存在的路径";
    cards[0].note = L"家庭版可用 · 进程启动即失败";
    cards[0].status = FormatInt(CountBanned(app.cfg)) + L" 条生效";
    cards[0].statusFg = CLR_OK;
    cards[0].statusBg = CLR_OKSOFT;

    cards[1].title = L"软件限制策略（SRP）";
    cards[1].key = L"HKLM\\...\\Safer\\CodeIdentifiers\\0\\Paths\\{GUID}";
    cards[1].note = L"专业版可选增强层";
    cards[1].status = L"可选";
    cards[1].statusFg = CLR_WARN;
    cards[1].statusBg = CLR_WARNSOFT;

    cards[2].title = L"「未授权」标记键";
    cards[2].key = L"HKCU\\Software\\Adobe\\<12 位哈希键>";
    cards[2].note = L"联网成功后由后台进程写回";
    cards[2].status = L"执行时自动清理";
    cards[2].statusFg = CLR_DANGER;
    cards[2].statusBg = CLR_DANGERSOFT;

    cards[3].title = L"授权缓存目录";
    cards[3].key = L"%LocalAppData%\\Adobe\\NGL\\ASNPsv2\r\n%ProgramData%\\Adobe\\SLStore";
    cards[3].note = L"删除前会先整体备份";
    cards[3].status = L"有备份";
    cards[3].statusFg = CLR_WARN;
    cards[3].statusBg = CLR_WARNSOFT;

    cards[4].title = L"授权配置项";
    cards[4].key = L"HKLM\\SOFTWARE\\Adobe\\Licensing\r\nHKLM\\SOFTWARE\\Adobe\\Identity";
    cards[4].note = L"只读检查，不修改";
    cards[4].status = L"只读";
    cards[4].statusFg = CLR_OK;
    cards[4].statusBg = CLR_OKSOFT;

    cards[5].title = L"操作留痕";
    cards[5].key = L"backup\\<时间戳>\\manifest.ini\r\nhosts.bak + *.reg + report.txt";
    cards[5].note = L"一键恢复依赖这些备份";
    cards[5].status = L"自动";
    cards[5].statusFg = CLR_OK;
    cards[5].statusBg = CLR_OKSOFT;

    const int top = c.top + S(52);
    const int gap = S(10);
    const int colW = (c.right - c.left - gap) / 2;
    const int rowH = (c.bottom - top - gap * 2) / 3;

    for (int i = 0; i < 6; ++i)
    {
        const int col = i % 2;
        const int row = i / 2;
        RECT card{ c.left + col * (colW + gap), top + row * (rowH + gap),
                   c.left + col * (colW + gap) + colW, top + row * (rowH + gap) + rowH };
        RoundBox(dc, card, S(8), CLR_CARD, CLR_LINE);

        RECT t{ card.left + S(12), card.top + S(9), card.right - S(94), card.top + S(28) };
        DrawTextIn(dc, cards[i].title, t, CLR_TEXT, g_font.bodyBold,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        RECT st{ card.right - S(92), card.top + S(9), card.right - S(12), card.top + S(9) + S(18) };
        DrawTag(dc, st, cards[i].status, cards[i].statusFg, cards[i].statusBg, g_font.fSmall);

        const int noteTop = card.bottom - S(27);

        RECT key{ card.left + S(12), card.top + S(32), card.right - S(12), noteTop - S(6) };
        RoundBox(dc, key, S(5), RGB(246, 248, 251), RGB(237, 241, 247));

        RECT keyText = key;
        keyText.left += S(8);
        keyText.right -= S(6);
        keyText.top += S(5);
        DrawTextIn(dc, cards[i].key, keyText, CLR_TEXT3, g_font.mono,
                   DT_LEFT | DT_TOP | DT_WORDBREAK);

        RECT note{ card.left + S(12), noteTop, card.right - S(12), card.bottom - S(8) };
        DrawTextIn(dc, cards[i].note, note, CLR_TEXT3, g_font.fSmall,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}

/* ---------- 视图：一键操作 ---------- */
static const wchar_t* kStepTitles[8] = {
    L"备份当前状态",
    L"检测防火墙配置",
    L"生成出站阻断规则",
    L"生成入站阻断规则",
    L"写入禁止启动项",
    L"加固 hosts",
    L"清理残留标记",
    L"验证与出报告"
};

static const wchar_t* kStepDescs[8] = {
    L"导出 hosts、规则清单与注册表相关键",
    L"确认服务运行，各配置文件防火墙已开启",
    L"按选中程序绝对路径创建 Block 规则",
    L"同批程序补充入站方向，避免外部连入",
    L"IFEO 重定向后台进程，可选叠加 SRP",
    L"追加标记段、校验编码、清 DNS 缓存",
    L"移除「未授权」注册表键与缓存写入",
    L"用 ping 校验域名、回读规则数、输出报告"
};

static void DrawViewOneStep(HDC dc, const Metrics& m, const AppState& app)
{
    const RECT c = m.rcContent;

    RECT hTitle{ c.left, c.top + S(2), c.left + S(320), c.top + S(24) };
    DrawTextIn(dc, L"一键执行 / 一键恢复", hTitle, CLR_TEXT, g_font.big,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hSub{ c.left, c.top + S(24), c.right, c.top + S(44) };
    DrawTextIn(dc, L"配置一次后记住选择，以后点一下就跑完全流程；恢复按备份逆向回滚",
               hSub, CLR_TEXT3, g_font.fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int top = c.top + S(52);
    const int cardH = S(116);
    const int colW = (c.right - c.left - S(12)) / 2;

    /* 执行卡 */
    RECT execCard{ c.left, top, c.left + colW, top + cardH };
    RoundBox(dc, execCard, S(9), RGB(244, 248, 255), RGB(211, 225, 250));

    RECT et{ execCard.left + S(16), execCard.top + S(10), execCard.right - S(16), execCard.top + S(32) };
    DrawTextIn(dc, L"一键执行", et, CLR_TEXT, g_font.h2, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT ed{ execCard.left + S(16), execCard.top + S(32), execCard.right - S(16), execCard.top + S(56) };
    DrawTextIn(dc, L"备份 → 启用防火墙 → 生成规则 → 禁止启动 → 写 hosts → 验证",
               ed, CLR_TEXT2, g_font.fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    RECT execBtn{ execCard.left + S(16), execCard.top + S(64),
                  execCard.left + S(16) + S(108), execCard.top + S(64) + S(34) };
    DrawButton(dc, execBtn, app.busy ? L"执行中…" : L"开始执行", 1, HIT_EXEC, app, g_font.bodyBold);

    RECT eHint{ execBtn.right + S(10), execCard.top + S(64), execCard.right - S(16), execCard.top + S(98) };
    DrawTextIn(dc, L"预计 8 步 / " + FormatInt(CountSelected(app.cfg)) + L" 个程序",
               eHint, CLR_TEXT3, g_font.fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT progTrack{ execCard.left + S(16), execCard.bottom - S(18),
                    execCard.right - S(16), execCard.bottom - S(12) };
    RoundBox(dc, progTrack, S(3), RGB(231, 236, 245), RGB(231, 236, 245));

    const int full = progTrack.right - progTrack.left;
    const int part = full * app.progress / 100;
    if (part > 0)
    {
        RECT fill{ progTrack.left, progTrack.top, progTrack.left + part, progTrack.bottom };
        const COLORREF cc = (app.progress >= 100) ? CLR_OK : CLR_PRIMARY;
        RoundBox(dc, fill, S(3), cc, cc);
    }

    /* 恢复卡 */
    RECT restoreCard{ execCard.right + S(12), top, execCard.right + S(12) + colW, top + cardH };
    RoundBox(dc, restoreCard, S(9), RGB(255, 248, 248), RGB(243, 210, 214));

    RECT rt{ restoreCard.left + S(16), restoreCard.top + S(10), restoreCard.right - S(16), restoreCard.top + S(32) };
    DrawTextIn(dc, L"一键恢复", rt, CLR_TEXT, g_font.h2, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT rd{ restoreCard.left + S(16), restoreCard.top + S(32), restoreCard.right - S(16), restoreCard.top + S(56) };
    DrawTextIn(dc, L"删除本工具创建的全部规则、IFEO 项与 hosts 屏蔽段",
               rd, CLR_TEXT2, g_font.fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    RECT restoreBtn{ restoreCard.left + S(16), restoreCard.top + S(64),
                     restoreCard.left + S(16) + S(108), restoreCard.top + S(64) + S(34) };
    DrawButton(dc, restoreBtn, L"恢复原状", 2, HIT_RESTORE, app, g_font.bodyBold);

    RECT rHint{ restoreBtn.right + S(10), restoreCard.top + S(64),
                restoreCard.right - S(16), restoreCard.top + S(98) };
    DrawTextIn(dc, L"仅回滚本工具改动", rHint, CLR_TEXT3, g_font.fSmall,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    /* 步骤列表 */
    RECT steps{ c.left, execCard.bottom + S(10), c.right, c.bottom };
    RoundBox(dc, steps, S(9), CLR_CARD, CLR_LINE);

    RECT stHead{ steps.left + 1, steps.top + 1, steps.right - 1, steps.top + S(32) };
    FillSolid(dc, stHead, CLR_SOFT);
    LineH(dc, stHead.left, stHead.right, stHead.bottom - 1, CLR_LINE);

    RECT stTitle{ stHead.left + S(13), stHead.top, stHead.left + S(120), stHead.bottom };
    DrawTextIn(dc, L"执行步骤", stTitle, CLR_TEXT, g_font.bodyBold,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    std::wstring stepHint = app.busy ? L"执行中…" : ((app.progress >= 100) ? L"全部完成" : L"待执行");
    RECT stInfo{ stHead.left + S(90), stHead.top, stHead.right - S(13), stHead.bottom };
    DrawTextIn(dc, stepHint, stInfo, CLR_TEXT3, g_font.fSmall,
               DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    const int rowH = S(32);
    int yy = stHead.bottom;

    for (int i = 0; i < 8; ++i)
    {
        if (yy + rowH > steps.bottom) break;

        RECT row{ steps.left + 1, yy, steps.right - 1, yy + rowH };
        const bool done = (app.progress >= 100) || (i < app.activeStep);
        const bool active = (!done && i == app.activeStep && app.busy);

        if (active) FillSolid(dc, row, RGB(247, 251, 255));
        else if (done) FillSolid(dc, row, RGB(251, 255, 253));

        RECT badge{ row.left + S(13), yy + (rowH - S(20)) / 2,
                    row.left + S(13) + S(20), yy + (rowH - S(20)) / 2 + S(20) };
        RoundBox(dc, badge, S(10),
                 active ? CLR_PRIMSOFT : (done ? CLR_OKSOFT : RGB(237, 241, 247)),
                 active ? CLR_PRIMSOFT : (done ? CLR_OKSOFT : RGB(237, 241, 247)));
        DrawTextIn(dc, done ? L"✓" : FormatInt(i + 1), badge,
                   active ? CLR_PRIMARY : (done ? CLR_OK : CLR_TEXT3),
                   g_font.fSmallBold, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        RECT title{ badge.right + S(10), yy, badge.right + S(10) + S(150), yy + rowH };
        DrawTextIn(dc, kStepTitles[i], title, CLR_TEXT, g_font.body,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        RECT desc{ title.right + S(6), yy, row.right - S(90), yy + rowH };
        DrawTextIn(dc, kStepDescs[i], desc, CLR_TEXT3, g_font.fSmall,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        std::wstring state = done ? L"已完成" : (active ? L"执行中…" : L"待执行");
        RECT stateRc{ row.right - S(88), yy, row.right - S(13), yy + rowH };
        DrawTextIn(dc, state, stateRc,
                   done ? CLR_OK : (active ? CLR_PRIMARY : CLR_TEXT3),
                   (done || active) ? g_font.fSmallBold : g_font.fSmall,
                   DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        LineH(dc, row.left, row.right, row.bottom - 1, RGB(240, 243, 248));
        yy += rowH;
    }
}

/* ---------- 视图：日志 ---------- */
static void DrawViewLog(HDC dc, const Metrics& m, const AppState& app)
{
    const RECT c = m.rcContent;

    RECT hTitle{ c.left, c.top + S(2), c.left + S(300), c.top + S(24) };
    DrawTextIn(dc, L"运行日志", hTitle, CLR_TEXT, g_font.big,
               DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT hSub{ c.left, c.top + S(24), c.right - S(110), c.top + S(44) };
    DrawTextIn(dc, L"实时输出执行过程，可导出为 txt 随问题反馈一起提交",
               hSub, CLR_TEXT3, g_font.fSmall, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int btnH = S(30);
    const int by = c.top + S(4);
    RECT expBtn{ c.right - S(88), by, c.right, by + btnH };
    DrawButton(dc, expBtn, L"导出日志", 0, HIT_EXPORTLOG, app, g_font.fSmall);

    RECT box{ c.left, c.top + S(52), c.right, c.bottom };
    RoundBox(dc, box, S(9), CLR_LOG_BG, RGB(27, 39, 64));

    RECT head{ box.left + S(12), box.top + S(9), box.right - S(12), box.top + S(9) + S(18) };

    RECT d1{ head.left, head.top + S(6), head.left + S(9), head.top + S(15) };
    RoundBox(dc, d1, S(4), RGB(255, 95, 87), RGB(255, 95, 87));

    RECT d2{ d1.right + S(6), head.top + S(6), d1.right + S(6) + S(9), head.top + S(15) };
    RoundBox(dc, d2, S(4), RGB(254, 188, 46), RGB(254, 188, 46));

    RECT d3{ d2.right + S(6), head.top + S(6), d2.right + S(6) + S(9), head.top + S(15) };
    RoundBox(dc, d3, S(4), RGB(40, 200, 64), RGB(40, 200, 64));

    RECT titleRc{ d3.right + S(10), head.top, head.right - S(70), head.bottom };
    DrawTextIn(dc, L"baiqin-automation-magic-tool.log", titleRc, RGB(143, 163, 196),
               g_font.mono, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    RECT clearRc{ head.right - S(52), head.top + S(1), head.right, head.top + S(1) + S(18) };
    RoundBox(dc, clearRc, S(4), RGB(22, 32, 54), RGB(42, 58, 87));
    DrawTextIn(dc, L"清空", clearRc, RGB(143, 163, 196), g_font.fSmall,
               DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    HitAdd(clearRc, HIT_CLEARLOG);

    LineH(dc, box.left + S(1), box.right - S(1), box.top + S(36), RGB(35, 47, 73));

    const int lineH = S(20);
    const int listTop = box.top + S(44);
    const int listBottom = box.bottom - S(8);
    const int viewH = listBottom - listTop;
    const int total = static_cast<int>(app.logs.size()) * lineH;
    const int maxScroll = (total > viewH) ? (total - viewH) : 0;

    int scroll = app.scrollLog;
    if (scroll > maxScroll) scroll = maxScroll;
    if (scroll < 0) scroll = 0;

    HRGN clip = CreateRectRgn(box.left + S(12), listTop, box.right - S(12), listBottom);
    SelectClipRgn(dc, clip);

    const COLORREF levelColors[4] = {
        RGB(88, 166, 255), RGB(58, 222, 155), RGB(232, 180, 74), RGB(255, 123, 133)
    };
    const wchar_t* levelNames[4] = { L"INFO", L"OK", L"WARN", L"ERR" };

    const int firstIndex = (lineH > 0) ? (scroll / lineH) : 0;

    for (size_t i = static_cast<size_t>(firstIndex); i < app.logs.size(); ++i)
    {
        const int yy = listTop + static_cast<int>(i) * lineH - scroll;
        if (yy >= listBottom) break;

        const LogEntry& e = app.logs[i];

        RECT tsRc{ box.left + S(14), yy, box.left + S(14) + S(58), yy + lineH };
        DrawTextIn(dc, e.time, tsRc, RGB(92, 112, 147), g_font.mono,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        const int idx = (e.level >= LV_INFO && e.level <= LV_ERR) ? static_cast<int>(e.level) : 0;
        RECT lvRc{ tsRc.right + S(4), yy, tsRc.right + S(4) + S(48), yy + lineH };
        DrawTextIn(dc, levelNames[idx], lvRc, levelColors[idx], g_font.mono,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        RECT msgRc{ lvRc.right + S(4), yy, box.right - S(14), yy + lineH };
        DrawTextIn(dc, e.msg, msgRc, CLR_LOG_TXT, g_font.mono,
                   DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    if (app.logs.empty())
    {
        RECT empty{ box.left, listTop + S(30), box.right, listTop + S(60) };
        DrawTextIn(dc, L"暂无日志，执行任意操作后此处会显示过程记录",
                   empty, RGB(120, 138, 170), g_font.fSmall,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    SelectClipRgn(dc, nullptr);
    DeleteObject(clip);
}

/* ============================================================
   UI：总绘制
   ============================================================ */
static void DrawAll(HDC dc, const AppState& app)
{
    g_hits.clear();

    Metrics m = GetMetrics(app.hwnd);
    FillSolid(dc, m.rcClient, CLR_PAGE);

    DrawTitleBar(dc, m, app);
    DrawStatusCards(dc, m, app);
    DrawNav(dc, m, app);

    switch (app.view)
    {
    case VIEW_TARGETS:  DrawViewTargets(dc, m, app);  break;
    case VIEW_FIREWALL: DrawViewFirewall(dc, m, app); break;
    case VIEW_HOSTS:    DrawViewHosts(dc, m, app);    break;
    case VIEW_REGISTRY: DrawViewRegistry(dc, m, app); break;
    case VIEW_ONESTEP:  DrawViewOneStep(dc, m, app);  break;
    case VIEW_LOG:      DrawViewLog(dc, m, app);      break;
    default: break;
    }

    DrawFooter(dc, m, app);
}

void InvalidateAll(HWND hwnd)
{
    InvalidateRect(hwnd, nullptr, FALSE);
}

/* ============================================================
   UI：刷新泵
   ============================================================ */
static void PumpUi(AppState& app)
{
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    InvalidateRect(app.hwnd, nullptr, FALSE);
    UpdateWindow(app.hwnd);
}

static void SetStep(AppState& app, int index, int percent)
{
    app.activeStep = index;
    app.progress = percent;
    PumpUi(app);
}

/* ============================================================
   业务：残留标记清理
   ============================================================ */
static void CleanSuspiciousAdobeKeys(AppState& app)
{
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Adobe", 0, KEY_READ, &key) != ERROR_SUCCESS)
    {
        LogPush(app, LV_INFO, L"未发现 HKCU\\Software\\Adobe，跳过标记清理");
        return;
    }

    std::vector<std::wstring> suspects;
    DWORD index = 0;
    while (true)
    {
        wchar_t sub[256];
        DWORD len = static_cast<DWORD>(ARRAYSIZE(sub));
        if (RegEnumKeyExW(key, index, sub, &len, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;
        ++index;

        if (lstrlenW(sub) != 12) continue;

        bool hexOnly = true;
        for (size_t i = 0; i < 12; ++i)
        {
            const wchar_t ch = sub[i];
            const bool isDigit = (ch >= L'0' && ch <= L'9');
            const bool isUpper = (ch >= L'A' && ch <= L'F');
            if (!isDigit && !isUpper)
            {
                hexOnly = false;
                break;
            }
        }
        if (hexOnly) suspects.push_back(sub);
    }
    RegCloseKey(key);

    if (suspects.empty())
    {
        LogPush(app, LV_INFO, L"未发现「未授权」标记键");
        return;
    }

    for (size_t i = 0; i < suspects.size(); ++i)
    {
        const std::wstring full = L"HKEY_CURRENT_USER\\Software\\Adobe\\" + suspects[i];

        if (!app.backupDir.empty())
        {
            const std::wstring regFile = CombinePath(app.backupDir, suspects[i] + L".reg");
            std::wstring out;
            DWORD ec = 0;
            RunProcess(CombinePath(SystemDir(), L"reg.exe"),
                       L"export \"" + full + L"\" \"" + regFile + L"\" /y", out, ec);
        }

        const std::wstring sub = std::wstring(L"Software\\Adobe\\") + suspects[i];
        if (RegDeleteKeyW(HKEY_CURRENT_USER, sub.c_str()) == ERROR_SUCCESS)
        {
            LogPush(app, LV_OK, L"已移除标记键 " + suspects[i]);
        }
        else
        {
            LogPush(app, LV_WARN, L"标记键删除失败：" + suspects[i]);
        }
    }
}

static int CountFilesUnder(const std::wstring& dir)
{
    WIN32_FIND_DATAW fd{};
    const std::wstring pattern = dir + L"\\*";
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;

    int count = 0;
    do
    {
        if (std::wstring(fd.cFileName) == L"." || std::wstring(fd.cFileName) == L"..") continue;
        ++count;
    } while (FindNextFileW(h, &fd) != FALSE);
    FindClose(h);
    return count;
}

static void BackupAdobeCaches(AppState& app)
{
    wchar_t localApp[MAX_PATH];
    localApp[0] = 0;
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, localApp)))
    {
        const std::wstring nglDir = CombinePath(std::wstring(localApp), L"Adobe\\NGL");
        if (PathExists(nglDir))
        {
            LogPush(app, LV_INFO, L"发现 NGL 缓存：" + FormatInt(CountFilesUnder(nglDir))
                    + L" 项（仅记录，不删除）");
        }
    }
}

/* ============================================================
   业务：一键执行
   ============================================================ */
static void WriteReport(const AppState& app)
{
    if (app.backupDir.empty()) return;

    const std::wstring report = CombinePath(app.backupDir, L"report.txt");
    HANDLE f = CreateFileW(report.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;

    std::string body;
    body += "BaiqinAutomationMagicTool v2.4.2 execution report\r\n";
    body += "Programs selected: " + std::to_string(CountSelected(app.cfg)) + "\r\n";
    body += "Processes banned: " + std::to_string(CountBanned(app.cfg)) + "\r\n";
    body += "Domains: " + std::to_string(app.cfg.domains.size()) + "\r\n";
    body += "Block inbound: " + std::string(app.cfg.blockInbound ? "yes" : "no") + "\r\n";

    DWORD written = 0;
    WriteFile(f, body.c_str(), static_cast<DWORD>(body.size()), &written, nullptr);
    CloseHandle(f);
}

void RunExecuteAll(AppState& app)
{
    if (app.busy) return;

    app.busy = true;
    app.progress = 0;
    app.activeStep = 0;
    app.statusText.clear();
    LogPush(app, LV_INFO, L"开始执行一键流程");

    /* 执行前重新解析路径：换机、换盘后在这里自动对齐，避免规则指向幽灵路径 */
    ResolveTargets(app.cfg);
    app.resolveSummary = BuildResolveSummary(app.cfg);
    {
        const int miss = static_cast<int>(app.cfg.targets.size()) - CountResolved(app.cfg);
        if (miss > 0)
        {
            LogPush(app, LV_WARN, L"有 " + FormatInt(miss)
                    + L" 个程序未解析到路径，将被跳过（可点「扫描本机」重试）");
        }
    }

    /* 步骤 1：备份 */
    SetStep(app, 0, 4);
    app.backupDir = EnsureBackupDir();
    LogPush(app, LV_OK, L"备份目录：" + app.backupDir);
    {
        std::wstring err;
        if (!HostsBackupTo(app, app.backupDir, &err))
        {
            LogPush(app, LV_WARN, err);
        }
    }
    WriteManifest(app, app.backupDir);
    BackupAdobeCaches(app);
    SetStep(app, 0, 12);

    /* 步骤 2：防火墙配置 */
    SetStep(app, 1, 16);
    if (app.cfg.ensureFirewall)
    {
        FirewallEnsureProfiles(app);
    }
    else
    {
        LogPush(app, LV_WARN, L"已跳过防火墙配置启用");
    }
    SetStep(app, 1, 25);

    /* 步骤 3：出站规则 */
    SetStep(app, 2, 30);
    {
        int okCount = 0;
        int skipCount = 0;
        std::map<std::wstring, bool> okUniq;
        for (size_t i = 0; i < app.cfg.targets.size(); ++i)
        {
            if (!app.cfg.targets[i].net) continue;
            if (!app.cfg.targets[i].resolved)
            {
                ++skipCount;
                continue;
            }
            std::wstring err;
            if (FirewallApplyRule(app, app.cfg.targets[i], &err))
            {
                ++okCount;
                okUniq[LowerCase(app.cfg.targets[i].path)] = true;
            }
            else LogPush(app, LV_ERR, err);
        }
        const int ruleCount = static_cast<int>(okUniq.size());
        LogPush(app, ruleCount > 0 ? LV_OK : LV_ERR,
                L"出站规则创建完成：" + FormatInt(ruleCount) + L" 条规则（条目 "
                + FormatInt(okCount) + L" 个"
                + (skipCount > 0 ? L" · 跳过未解析 " + FormatInt(skipCount) : L"")
                + L"）");
        SetStep(app, 2, 50);
    }

    /* 步骤 4：入站规则 */
    SetStep(app, 3, 54);
    LogPush(app, app.cfg.blockInbound ? LV_OK : LV_INFO,
            app.cfg.blockInbound ? L"入站阻断已随规则一并写入" : L"未启用入站阻断");
    SetStep(app, 3, 62);

    /* 步骤 5：禁止启动 */
    SetStep(app, 4, 66);
    {
        int okCount = 0;
        for (size_t i = 0; i < app.cfg.targets.size(); ++i)
        {
            if (!app.cfg.targets[i].ban) continue;
            if (!app.cfg.targets[i].resolved) continue;
            std::wstring err;
            if (RegistryBanProcess(app, app.cfg.targets[i].path, &err)) ++okCount;
            else LogPush(app, LV_ERR, err);
        }
        LogPush(app, okCount > 0 ? LV_OK : LV_INFO,
                L"IFEO 禁止启动写入：" + FormatInt(okCount) + L" 个进程");
        SetStep(app, 4, 74);
    }

    /* 步骤 6：hosts */
    SetStep(app, 5, 78);
    if (HostsWriteBlock(app))
    {
        LogPush(app, LV_OK, L"hosts 已写入 "
                + FormatInt(static_cast<int>(app.cfg.domains.size())) + L" 条域名");
    }
    SetStep(app, 5, 86);

    /* 步骤 7：清理残留 */
    SetStep(app, 6, 90);
    CleanSuspiciousAdobeKeys(app);
    SetStep(app, 6, 94);

    /* 步骤 8：验证 */
    SetStep(app, 7, 96);
    HostsVerify(app);
    WriteReport(app);
    LogPush(app, LV_OK, L"一键执行完成，报告已写入备份目录");

    app.progress = 100;
    app.activeStep = 8;
    app.applied = DetectAppliedByHosts();
    app.busy = false;
    app.statusText = L"一键执行完成 · 备份位于 backup 目录";
    InvalidateAll(app.hwnd);
}

void RunRestoreAll(AppState& app)
{
    if (app.busy) return;

    app.busy = true;
    app.progress = 0;
    app.statusText.clear();
    LogPush(app, LV_INFO, L"开始恢复流程");

    SetStep(app, 0, 12);
    LogPush(app, LV_INFO, L"删除本工具创建的全部防火墙规则");
    FirewallRemoveAll(app);
    SetStep(app, 0, 40);

    SetStep(app, 1, 46);
    LogPush(app, LV_INFO, L"移除 IFEO 禁止启动项");
    RegistryRemoveAll(app);
    SetStep(app, 1, 64);

    SetStep(app, 2, 72);
    LogPush(app, LV_INFO, L"还原 hosts");
    HostsRemoveBlock(app);
    SetStep(app, 2, 88);

    SetStep(app, 3, 94);
    LogPush(app, LV_OK, L"恢复完成，系统已回到执行前状态");

    app.applied = DetectAppliedByHosts();
    app.progress = 0;
    app.activeStep = 0;
    app.busy = false;
    app.statusText = L"已恢复原状";
    InvalidateAll(app.hwnd);
}

/* ============================================================
   UI：交互处理
   ============================================================ */
static void ToggleAllTargets(AppState& app, bool on)
{
    for (size_t i = 0; i < app.cfg.targets.size(); ++i)
    {
        app.cfg.targets[i].net = on;
    }
    InvalidateAll(app.hwnd);
}

static void AddTargetInteractive(AppState& app)
{
    wchar_t file[1024];
    file[0] = 0;

    OPENFILENAMEW ofn{};
    ofn.lStructSize = static_cast<DWORD>(sizeof(ofn));
    ofn.hwndOwner = app.hwnd;
    ofn.lpstrFilter = L"可执行文件 (*.exe)\0*.exe\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = static_cast<DWORD>(ARRAYSIZE(file));
    ofn.lpstrTitle = L"选择要加入管控的程序";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameW(&ofn) == FALSE) return;

    std::wstring err;
    if (AddTargetByPath(app.cfg, file, &err))
    {
        LogPush(app, LV_OK, L"已添加：" + std::wstring(file));
    }
    else
    {
        LogPush(app, LV_WARN, err);
    }
    InvalidateAll(app.hwnd);
}

static void HandleClick(AppState& app, int id)
{
    if (id >= HIT_NAV0 && id <= HIT_NAV0 + 5)
    {
        app.view = id - HIT_NAV0;
        InvalidateAll(app.hwnd);
        return;
    }

    if (id >= HIT_TGTROW && id < HIT_TGTROW + 800)
    {
        const int encoded = id - HIT_TGTROW;
        const int idx = encoded / 4;
        const int field = encoded % 4;

        if (idx >= 0 && idx < static_cast<int>(app.cfg.targets.size()))
        {
            TargetItem& t = app.cfg.targets[static_cast<size_t>(idx)];
            if (field == 2) t.ban = !t.ban;
            else t.net = !t.net;
            InvalidateAll(app.hwnd);
        }
        return;
    }

    if (id >= HIT_HOSTDEL && id < HIT_HOSTDEL + 500)
    {
        const int idx = id - HIT_HOSTDEL;
        if (idx >= 0 && idx < static_cast<int>(app.cfg.domains.size()))
        {
            app.cfg.domains.erase(app.cfg.domains.begin() + idx);
            LogPush(app, LV_INFO, L"已从屏蔽列表移除一条域名");
            InvalidateAll(app.hwnd);
        }
        return;
    }

    if (id >= HIT_SWTCH && id < HIT_SWTCH + 10)
    {
        const int which = id - HIT_SWTCH;
        if (which == 0) app.cfg.blockOutbound = !app.cfg.blockOutbound;
        else if (which == 1) app.cfg.blockInbound = !app.cfg.blockInbound;
        else if (which == 2) app.cfg.persistentStore = !app.cfg.persistentStore;
        InvalidateAll(app.hwnd);
        return;
    }

    switch (id)
    {
    case HIT_SEARCHBOX:
        app.searchFocus = true;
        InvalidateAll(app.hwnd);
        break;

    case HIT_SCAN:
        /* 扫描同样走后台线程：界面不冻结，完成后由 WM_APP_RESOLVE_DONE 刷新 */
        if (StartResolveJob(app, RESOLVE_SCAN))
        {
            LogPush(app, LV_INFO, L"开始扫描本机（后台进行，界面可继续操作）");
        }
        else
        {
            LogPush(app, LV_WARN, L"已有解析任务在运行，请稍候");
        }
        break;

    case HIT_ADD:
        AddTargetInteractive(app);
        break;

    case HIT_SELALL:
        ToggleAllTargets(app, CountSelected(app.cfg) != static_cast<int>(app.cfg.targets.size()));
        break;

    case HIT_ALLON:
        ToggleAllTargets(app, true);
        LogPush(app, LV_INFO, L"已全部开启管控");
        break;

    case HIT_ALLOFF:
        ToggleAllTargets(app, false);
        LogPush(app, LV_INFO, L"已全部关闭管控");
        break;

    case HIT_CLEANFW:
        FirewallRemoveAll(app);
        app.applied = false;
        LogPush(app, LV_OK, L"已清理本工具创建的全部防火墙规则");
        break;

    case HIT_REGENFW:
    {
        if (app.busy) break;
        app.busy = true;
        FirewallEnsureProfiles(app);

        int okCount = 0;
        for (size_t i = 0; i < app.cfg.targets.size(); ++i)
        {
            if (!app.cfg.targets[i].net) continue;
            std::wstring err;
            if (FirewallApplyRule(app, app.cfg.targets[i], &err)) ++okCount;
            else LogPush(app, LV_ERR, err);
            PumpUi(app);
        }
        app.busy = false;
        LogPush(app, LV_OK, L"规则重建完成：" + FormatInt(okCount) + L" 个程序");
        break;
    }

    case HIT_BACKUP:
    {
        const std::wstring dir = EnsureBackupDir();
        std::wstring err;
        if (HostsBackupTo(app, dir, &err)) LogPush(app, LV_OK, L"hosts 已备份到 " + dir);
        else LogPush(app, LV_ERR, err);
        break;
    }

    case HIT_WRITEHOSTS:
        if (HostsWriteBlock(app)) LogPush(app, LV_OK, L"hosts 屏蔽段已写入");
        break;

    case HIT_REMOVEHOSTS:
        if (HostsRemoveBlock(app)) LogPush(app, LV_OK, L"hosts 屏蔽段已移除");
        break;

    case HIT_VERIFYHOSTS:
        HostsVerify(app);
        break;

    case HIT_SCANRESIDUE:
        LogPush(app, LV_INFO, L"正在扫描本地残留标记");
        CleanSuspiciousAdobeKeys(app);
        break;

    case HIT_EXEC:
        RunExecuteAll(app);
        break;

    case HIT_RESTORE:
        RunRestoreAll(app);
        break;

    case HIT_SAVECFG:
        if (ConfigSave(app.cfg, IniPath())) LogPush(app, LV_OK, L"配置已保存到 ini");
        else LogPush(app, LV_ERR, L"配置保存失败");
        break;

    case HIT_EXPTCFG:
    {
        const std::wstring dir = EnsureBackupDir();
        const std::wstring copy = CombinePath(dir, APP_INI_FILE);
        ConfigSave(app.cfg, IniPath());
        if (CopyFileW(IniPath().c_str(), copy.c_str(), FALSE))
        {
            LogPush(app, LV_OK, L"配置已导出到 " + copy);
        }
        break;
    }

    case HIT_GOTOEXEC:
        app.view = VIEW_ONESTEP;
        InvalidateAll(app.hwnd);
        break;

    case HIT_EXPORTLOG:
    {
        const std::wstring dir = EnsureBackupDir();
        const std::wstring file = CombinePath(dir, L"run.log");
        HANDLE f = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f != INVALID_HANDLE_VALUE)
        {
            std::string body;
            for (size_t i = 0; i < app.logs.size(); ++i)
            {
                body += WideToAnsi(app.logs[i].time);
                body += "  ";
                body += WideToAnsi(app.logs[i].msg);
                body += "\r\n";
            }
            DWORD written = 0;
            WriteFile(f, body.c_str(), static_cast<DWORD>(body.size()), &written, nullptr);
            CloseHandle(f);
            LogPush(app, LV_OK, L"日志已导出到 " + file);
        }
        break;
    }

    case HIT_CLEARLOG:
        app.logs.clear();
        InvalidateAll(app.hwnd);
        break;

    default:
        break;
    }

    InvalidateAll(app.hwnd);
}

/* ============================================================
   窗口过程
   ============================================================ */
static void OnPaint(AppState& app)
{
    PAINTSTRUCT ps{};
    HDC dc = BeginPaint(app.hwnd, &ps);
    if (dc == nullptr) return;

    RECT rcClient;
    GetClientRect(app.hwnd, &rcClient);

    const int w = rcClient.right - rcClient.left;
    const int h = rcClient.bottom - rcClient.top;

    HDC memDc = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, w > 0 ? w : 1, h > 0 ? h : 1);
    HGDIOBJ oldBmp = SelectObject(memDc, bmp);

    DrawAll(memDc, app);

    BitBlt(dc, 0, 0, w, h, memDc, 0, 0, SRCCOPY);

    SelectObject(memDc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(memDc);
    EndPaint(app.hwnd, &ps);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    AppState& app = g_app;

    switch (msg)
    {
    case WM_CREATE:
        app.hwnd = hwnd;
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_APP_RESOLVE_DONE:
        ApplyResolveJob(app, reinterpret_cast<ResolveJob*>(lParam));
        return 0;

    case WM_PAINT:
        OnPaint(app);
        return 0;

    case WM_SIZE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_GETMINMAXINFO:
    {
        MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = S(1000);
        mmi->ptMinTrackSize.y = S(680);
        return 0;
    }

    case WM_MOUSEMOVE:
    {
        POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        const int hot = HitTest(pt);
        if (hot != app.hoverId)
        {
            app.hoverId = hot;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }

    case WM_LBUTTONDOWN:
    {
        POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        HandleClick(app, HitTest(pt));
        return 0;
    }

    case WM_MOUSEWHEEL:
    {
        const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        const int step = (delta > 0) ? -S(60) : S(60);

        if (app.view == VIEW_TARGETS) app.scrollTargets += step;
        else if (app.view == VIEW_HOSTS) app.scrollHosts += step;
        else if (app.view == VIEW_LOG) app.scrollLog += step;

        if (app.scrollTargets < 0) app.scrollTargets = 0;
        if (app.scrollHosts < 0) app.scrollHosts = 0;
        if (app.scrollLog < 0) app.scrollLog = 0;

        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_CHAR:
    {
        if (!app.searchFocus) return 0;

        const wchar_t ch = static_cast<wchar_t>(wParam);
        if (ch == 8)
        {
            if (!app.searchText.empty()) app.searchText.erase(app.searchText.size() - 1);
        }
        else if (ch == 27)
        {
            app.searchText.clear();
            app.searchFocus = false;
        }
        else if (ch >= 32)
        {
            app.searchText.push_back(ch);
        }

        app.scrollTargets = 0;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_KEYDOWN:
        if (wParam == static_cast<WPARAM>(VK_RETURN) && app.searchFocus)
        {
            app.searchFocus = false;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_DESTROY:
        /* 关闭时不落盘：临时解析结果不能当配置存，避免同名进程抢占污染 ini */
        PostQuitMessage(0);
        return 0;

    default:
        break;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* ============================================================
   入口
   ============================================================ */
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR lpCmdLine, INT nCmdShow)
{
    (void)hPrevInstance;
    (void)lpCmdLine;

    SetProcessDPIAware();

    HDC screen = GetDC(nullptr);
    if (screen != nullptr)
    {
        g_dpi = GetDeviceCaps(screen, LOGPIXELSX);
        ReleaseDC(nullptr, screen);
    }
    if (g_dpi <= 0) g_dpi = 96;

    InitFonts();

    g_app.hwnd = nullptr;
    g_app.view = VIEW_TARGETS;
    g_app.busy = false;
    g_app.searchFocus = false;
    g_app.hoverId = HIT_NONE;
    g_app.progress = 0;
    g_app.activeStep = 0;
    g_app.scrollTargets = 0;
    g_app.scrollHosts = 0;
    g_app.scrollLog = 0;

    /* 只做轻量加载：窗口出现前绝不做任何全盘 IO，
       否则换机/换路径首启会长时间白屏（实测旧逻辑 18 秒） */
    ConfigLoad(g_app.cfg, IniPath());
    g_app.resolving = false;
    g_app.applied = DetectAppliedByHosts();
    g_app.resolveSummary = L"正在解析本机路径…";

    LogPush(g_app, LV_INFO, std::wstring(APP_TITLE) + L" v" + APP_VERSION + L" 启动");
    LogPush(g_app, IsProcessElevated() ? LV_OK : LV_WARN,
            IsProcessElevated() ? L"已获得管理员权限" : L"当前不是管理员，防火墙与 hosts 操作会失败");

    if (!IsProcessElevated())
    {
        if (RelaunchElevated())
        {
            FreeFonts();
            return 0;
        }
    }

    WNDCLASSEXW wc{};
    wc.cbSize = static_cast<UINT>(sizeof(wc));
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    /* 用编译进 exe 的图标资源：标题栏 / 任务栏 / Alt-Tab 全部取这一份 */
    wc.hIcon = static_cast<HICON>(LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
    wc.hIconSm = static_cast<HICON>(LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
    if (wc.hIcon == nullptr) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    if (wc.hIconSm == nullptr) wc.hIconSm = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"BaiqinAutomationMagicToolWnd";

    if (RegisterClassExW(&wc) == 0)
    {
        FreeFonts();
        return 0;
    }

    RECT work{ 0, 0, S(1280), S(800) };
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);

    const int workW = work.right - work.left;
    const int workH = work.bottom - work.top;

    int wantW = S(1280);
    int wantH = S(800);
    if (wantW > workW - S(16)) wantW = workW - S(16);
    if (wantH > workH - S(16)) wantH = workH - S(16);
    if (wantW < S(1000)) wantW = S(1000);
    if (wantH < S(660)) wantH = S(660);

    RECT desired{ 0, 0, wantW, wantH };
    AdjustWindowRectEx(&desired, WS_OVERLAPPEDWINDOW, FALSE, 0);

    const int winW = desired.right - desired.left;
    const int winH = desired.bottom - desired.top;
    int posX = work.left + (workW - winW) / 2;
    int posY = work.top + (workH - winH) / 2;
    if (posX < work.left) posX = work.left;
    if (posY < work.top) posY = work.top;

    HWND hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        APP_TITLE,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        posX, posY,
        winW,
        winH,
        nullptr, nullptr, hInstance, nullptr);

    if (hwnd == nullptr)
    {
        FreeFonts();
        return 0;
    }

    g_app.hwnd = hwnd;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    /* 窗口已经在屏幕上了，路径解析才开始，慢也只会更新统计条，不会白屏 */
    StartResolveJob(g_app, RESOLVE_ONLY);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    FreeFonts();
    return static_cast<int>(msg.wParam);
}
