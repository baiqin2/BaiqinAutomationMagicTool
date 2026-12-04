#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>

#include <string>
#include <vector>

/* ============================================================
   基本信息
   ============================================================ */
#define APP_NAME        L"BaiqinAutomationMagicTool"
#define APP_TITLE       L"Baiqin Automation Magic Tool"
#define APP_VERSION     L"2.4.2"
#define APP_VENDOR      L"Baiqin"
#define APP_LICENSE     L"Copyright (C) 2026 柏钦软件工作室"
#define APP_INI_FILE    L"BaiqinAutomationMagicTool.ini"

/* 图标资源 ID，与 .rc 中的 IDI_APP_ICON 保持一致 */
#define IDI_APP_ICON    101

/* 目标程序类别，用于界面分类标签 */
enum class TargetKind
{
    Main       = 0,   /* 主程序本体 */
    Core       = 1,   /* 授权链路核心进程 */
    Background = 2,   /* 后台服务 */
    Ui         = 3    /* 面板 / 内嵌浏览器渲染 */
};

/* 路径来源：指示本条路径是本次运行从哪里解析出来的 */
enum class PathSource
{
    None      = 0,   /* 未解析到 */
    Manual    = 1,   /* 用户手动添加 */
    Process   = 2,   /* 正在运行的进程 */
    Cache     = 3,   /* ini 缓存（已校验存在） */
    Uninstall = 4,   /* 卸载表 InstallLocation / DisplayIcon */
    AdobeReg  = 5,   /* HKLM\SOFTWARE\Adobe\<产品>\<版本>\ApplicationPath */
    AppPaths  = 6,   /* App Paths */
    Scan      = 7,   /* 盘符枚举 + 目录名回溯 */
    Fixed     = 8    /* 各盘约定目录（Program Files\Adobe 等） */
};

/* 一个受管控的程序条目：只存"意图"(产品/文件名),路径是运行时事实 */
struct TargetItem
{
    std::wstring name;       /* 显示名，与 exe 同名 */
    std::wstring exe;        /* 文件名，如 Photoshop.exe（解析的键） */
    std::wstring product;    /* 产品键：photoshop/premiere/shared… 空=未归类 */
    std::wstring path;       /* 本次解析到的绝对路径；为空表示未解析 */
    std::wstring lastPath;   /* 上次解析成功路径，仅作缓存校验 */
    TargetKind   kind;       /* 类别 */
    PathSource   source;     /* 本次路径来源 */
    bool         resolved;   /* 本次是否解析到真实存在的文件 */
    bool         manual;     /* 手动添加：路径即权威，不做自动改写 */
    bool         net;        /* 防火墙禁止联网 */
    bool         ban;        /* 禁止进程启动（IFEO） */
};

/* 全部可持久化配置 */
struct AppConfig
{
    bool blockOutbound;      /* 出站阻断 */
    bool blockInbound;       /* 入站阻断 */
    bool persistentStore;    /* 同时写持久化存储 */
    bool ensureFirewall;     /* 执行前自动启用各配置文件防火墙 */
    std::vector<std::wstring> domains;   /* hosts 屏蔽域名 */
    std::vector<TargetItem>   targets;   /* 受管控程序清单 */
};

/* 日志级别 */
enum LogLevel
{
    LV_INFO = 0,
    LV_OK   = 1,
    LV_WARN = 2,
    LV_ERR  = 3
};

struct LogEntry
{
    std::wstring time;
    LogLevel     level;
    std::wstring msg;
};

/* 界面视图编号 */
enum ViewId
{
    VIEW_TARGETS  = 0,
    VIEW_FIREWALL = 1,
    VIEW_HOSTS    = 2,
    VIEW_REGISTRY = 3,
    VIEW_ONESTEP  = 4,
    VIEW_LOG      = 5
};

/* 全局运行状态 */
struct AppState
{
    HWND         hwnd;
    AppConfig    cfg;
    int          view;
    bool         busy;
    std::vector<LogEntry> logs;
    std::wstring searchText;
    bool         searchFocus;
    int          scrollTargets;
    int          scrollHosts;
    int          scrollLog;
    int          hoverId;
    int          progress;
    int          activeStep;
    bool         resolving;      /* 后台路径解析任务是否在跑（与 busy 分开，键盘操作仍可用） */
    std::wstring backupDir;      /* 本次备份目录 */
    std::wstring statusText;     /* 底部状态补充信息 */
    std::wstring resolveSummary; /* 路径解析统计，如「已解析 82/83 · 注册表 76 · 卸载表 4」 */
    bool         applied;        /* 拦截是否实际生效（一键执行后置真，恢复后置假） */
};

/* ============================================================
   公共工具（实现位于 .cpp）
   ============================================================ */
std::wstring ExeDirectory();
std::wstring CombinePath(const std::wstring& a, const std::wstring& b);
bool         PathExists(const std::wstring& p);
std::wstring FileNameOf(const std::wstring& p);
std::wstring TimeStamp();

bool         RunProcess(const std::wstring& exePath,
                        const std::wstring& args,
                        std::wstring&       output,
                        DWORD&              exitCode);

bool         IsProcessElevated();
bool         RelaunchElevated();

void         LogPush(AppState& app, LogLevel level, const std::wstring& msg);

/* 配置读写 */
void         ConfigLoad(AppConfig& cfg, const std::wstring& iniPath);
bool         ConfigSave(const AppConfig& cfg, const std::wstring& iniPath);

/* 目标扫描：allowDiskScan 为 true 时才允许盘符索引（用户点「扫描本机」） */
void         ScanAdobeTargets(AppConfig& cfg, bool allowDiskScan = true);
void         ApplyDefaultSelection(AppConfig& cfg);
bool         AddTargetByPath(AppConfig& cfg, const std::wstring& exePath, std::wstring* err);

/* 运行时路径解析：把「意图」解析成「本机事实」，不依赖绝对路径 */
void         ResolveTargets(AppConfig& cfg, bool allowDiskScan = false);
int          CountResolved(const AppConfig& cfg);
const wchar_t* PathSourceLabel(PathSource s);
std::wstring  BuildResolveSummary(const AppConfig& cfg);

/* 防火墙 */
std::wstring FirewallRuleName(const std::wstring& exePath);
bool         FirewallEnsureProfiles(AppState& app);
bool         FirewallApplyRule(AppState& app, const TargetItem& item, std::wstring* err);
bool         FirewallRemoveAll(AppState& app);

/* 注册表 */
bool         RegistryBanProcess(AppState& app, const std::wstring& exePath, std::wstring* err);
bool         RegistryRemoveAll(AppState& app);

/* hosts */
bool         HostsBackupTo(AppState& app, const std::wstring& dir, std::wstring* err);
bool         HostsWriteBlock(AppState& app);
bool         HostsRemoveBlock(AppState& app);
int          HostsVerify(AppState& app);

/* 一键流程 */
void         RunExecuteAll(AppState& app);
void         RunRestoreAll(AppState& app);

/* 界面 */
void         InvalidateAll(HWND hwnd);
std::wstring FormatInt(int v);

/* 用到的 GDI 资源句柄集合 */
struct GdiSet
{
    HFONT brand;
    HFONT title;
    HFONT h2;
    HFONT body;
    HFONT bodyBold;
    HFONT fSmall;
    HFONT fSmallBold;
    HFONT mono;
    HFONT big;
    HFONT icon;
};
