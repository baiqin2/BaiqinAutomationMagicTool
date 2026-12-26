# Baiqin Automation Magic Tool 程序简介

## 一、基本信息

| 属性                  | 内容                                                                                     |
| ------------------- | -------------------------------------------------------------------------------------- |
| 文件名                 | `baiqinautomationmagictool.exe`                                                        |
| 文件大小                | 552KB                                                                   |
| 文件类型                | PE32+ 可执行文件（Windows GUI 程序，x86-64 原生 C/C++，MSVC 编译）                                    |
| 备用下载渠道               | [蓝奏云跳转后密码：7ymb，然后再点击“下载”按钮](https://wwbfz.lanzout.com/ivLcg4kuot1e)    |
| 版本号                 | 2.4.2                                                                                  |
| 产品名称                | Baiqin Automation Magic Tool                                                           |
| 官方描述（版本信息 Comments） | *Per-process network guard for Adobe suite on Windows*（Windows 上针对 Adobe 套件的进程级网络防护工具） |
| 版权声明                | Copyright (C) 2026 柏钦软件工作室                                                                            |
| 编译时间戳               | 2026-‎12-‎04，‏‎19:10:25 UTC                                                                |
| 提权方式                | manifest 为 `asInvoker`（默认普通权限启动，需要管理员权限的操作通过 `runas` 重新拉起自身提权）                         |
| 图标                  | "BA" 字样 + 盾牌拦截标志                                                                       |
| 运行库依赖               | KERNEL32 / USER32 / GDI32 / COMDLG32 / ADVAPI32 / SHELL32（均为 Windows 系统库，无第三方运行时依赖）    |

**一句话概括**：这是一款针对 Windows 平台 Adobe 全家桶（Photoshop、Premiere、Illustrator 等）的「网络拦截 + 进程封锁」工具，通过防火墙规则、hosts 劫持、IFEO 映像劫持、软件限制策略（SRP）四种手段，阻断 Adobe 程序的联网验证、授权激活与后台进程，属于 Adobe 正版验证/授权拦截类工具（与 GenP 等工具同类）。

---

## 二、程序功能

- **原生 Win32 C++ 程序**：非 PyInstaller / .NET / Go / Electron 打包，代码量小（.text 节约 230KB），单文件绿色运行。
- **UI 为纯 GDI 手绘界面**：使用 Microsoft YaHei UI / Segoe UI / Consolas 字体，支持中文环境（版本资源语言为 0804 简体中文）。
- **核心用途明确指向 Adobe**：程序内置约 40 个 Adobe 授权/验证/遥测域名黑名单，以及 11 款 Adobe 主程序的进程/路径清单。

---

## 三、主要功能模块

### 1. 防火墙拦截（Firewall）

- 调用 `netsh.exe advfirewall` 创建 Windows 防火墙出入站阻断规则，规则名统一为 `Block-BAMT-*` 前缀（BAMT = Baiqin Automation Magic Tool）。
- 可为指定的 Adobe 进程分别添加 **出站拦截（dir=out action=block）** 和 **入站拦截（dir=in action=block）** 规则。
- 支持 `set allprofiles state on` 确保所有防火墙配置文件（域/专用/公用）处于开启状态。
- 支持删除已创建的规则；配置项含 `BlockOutbound` / `BlockInbound` / `EnsureProfiles` / `PersistentStore`。
<img width="1282" height="832" alt="运行图1" src="https://github.com/user-attachments/assets/339434be-4409-4382-9f28-343ad22e10a7" />

### 2. hosts 文件拦截（Hosts）

- 向 `C:\Windows\System32\drivers\etc\hosts` 写入形如 `0.0.0.0 <域名>` 的屏蔽记录，写入区域带明确的标记注释：

  ```
  # === BaiqinAutomationMagicTool BEGIN ===
  ...屏蔽记录...
  # === BaiqinAutomationMagicTool END ===
  ```
- 修改前自动备份（`hosts.bak` / `.prev`），可恢复；处理 BOM 与 ANSI 编码差异。
- 修改后执行 `ipconfig /flushdns` 刷新 DNS 缓存。
- 内置约 40 个 Adobe 域名黑名单，覆盖授权、激活、正版校验、遥测统计、更新分发等：
  - 授权/激活类：`lmlicenseservice.adobe.com`、`activate.adobe.com`、`practivate.adobe.com`、`license.adobe.com`、`licensing.adobe.com`、`authorize.adobe.com`
  - 正版校验类：`genuine.adobe.com`、`prod.adobegenuine.com`
  - 云服务/账号类：`ims-na1.adobelogin.com`、`cc-api-data.adobe.io`、`ccmd.adobe.com`、`hb.adobe.com`
  - 遥测/统计类：`sstats.adobedtm.com`、`smetrics.adobedtm.com`、`assets.adobedtm.com`、`tr.adobestats.com`、`r.adobestats.com`
  - 更新/下载类：`updates.adobe.com`、`download.adobe.com`、`swupdl.adobe.com`、`armmf.adobe.com`、`swupmf.adobe.com`
  - 其他：`lws.adobe.com`、`ags.adobe.com`、`lcs-cops.adobe.io`、`na1r.services.adobe.com`、`nslookup`/`ping` 可用于验证域名封锁效果。
  - 
<img width="1282" height="832" alt="运行图2" src="https://github.com/user-attachments/assets/27c1caf8-4dc5-4e78-ac55-0ccbcdbc5665" />


### 3. IFEO 映像劫持（进程封锁）

- 利用 Windows 注册表劫持机制 `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\<进程名>`，将 `Debugger` 值指向 `C:\Windows\System32\BAMT_Blocked.exe`，使被列入名单的 Adobe 进程一启动即被替换为空程序，等于"禁止运行"。
- 封锁目标分两类：
  - **主程序**：Photoshop.exe、Adobe Premiere Pro.exe、AfterFX.exe、Illustrator.exe、InDesign.exe、lightroom.exe、Adobe Audition.exe、Adobe Media Encoder.exe、Animate.exe、Bridge.exe、Acrobat.exe
  - **后台组件/服务**：CCXProcess.exe、CCLibrary.exe、CoreSync.exe、node.exe、LogTransport2.exe、CRLogTransport.exe、armsvc.exe、AdobeIPCBroker.exe、Adobe Desktop Service.exe、Creative Cloud.exe、Adobe Crash Processor.exe、AdobeNotificationClient.exe、AdobeCollabSync.exe、msedgewebview2.exe（Adobe 嵌入 WebView 场景）等。
- 通过 `CreateToolhelp32Snapshot` / `Process32FirstW` / `OpenProcess` 枚举系统进程，识别正在运行的 Adobe 组件。
- IFEO 规则同样保存到配置（`[Ifeo]` 节 Exe%d / Rules）。



### 4. 软件限制策略（SRP）

- 写入 `HKLM\...\Policies\Safer\CodeIdentifiers\0\Paths\{GUID}` 注册表路径规则，从系统层面限制指定路径下的程序运行（另一种进程封锁手段）。

### 5. Adobe 授权数据清理 / 注册表导出

- 自动探测 Adobe 安装位置：读取卸载表（`...\CurrentVersion\Uninstall` 中含 "adobe" 的项的 `InstallLocation` / `DisplayIcon`）、`App Paths`、`SOFTWARE\Adobe`，并扫描 `Program Files\Adobe`、`Program Files (x86)\Adobe`、`Program Files\Common Files\Adobe`、`ProgramData\Adobe` 等目录。
- 导出/备份注册表：调用 `reg.exe export` 将 `HKCU\Software\Adobe\...` 各子键导出为 `.reg` 文件，支持删除键值。
- 涉及 Adobe 授权体系的关键位置：
  - `%LocalAppData%\Adobe\NGL\ASNPsv2`（NGL 授权快照）
  - `%ProgramData%\Adobe\SLStore`（许可存储库）
  - `HKLM\SOFTWARE\Adobe\Licensing`、`HKLM\SOFTWARE\Adobe\Identity`
  - `HKCU\Software\Adobe\<产品>` 键值
<img width="1282" height="832" alt="运行图3" src="https://github.com/user-attachments/assets/4af8bd99-905a-4309-98a8-9553ea6a31ff" />

### 6. 备份与还原

- 所有操作写入带时间戳（`%04d%02d%02d_%02d%02d%02d` 命名）的备份目录 `backup\<时间>\`，包含 `manifest.ini`、`*.reg`、`hosts.bak`、`report.txt`，支持一键还原。
- 
<img width="1282" height="832" alt="运行图4" src="https://github.com/user-attachments/assets/7664ecfc-16f7-4e6f-9b29-e0f9d62daeda" />


### 7. 配置持久化（INI）

- 配置文件 `BaiqinAutomationMagicTool.ini`，节区包括：
  - `[General]`：版本号、LastPath 等
  - `[Firewall]`：BlockOutbound / BlockInbound / EnsureProfiles
  - `[Hosts]`：Count、Domain%d（域名黑名单）
  - `[Targets]`：Path / Product / Kind / Manual（目标进程清单）
  - `[Ifeo]`：Exe%d、Rule%d、Rules

### 8. 诊断与日志

- 连通性诊断：对被封锁域名执行 `ping`（`-n 1 -w 800`）与 `nslookup` 验证拦截效果。
- 日志文件：`baiqin-automation-magic-tool.log` / `run.log`，分级 INFO / WARN。
- 操作结果输出 `report.txt`，支持 txt 报告导出。
- 
<img width="1282" height="832" alt="运行图5" src="https://github.com/user-attachments/assets/c328c6e4-4940-4aa1-adf9-f28817961ca6" />


### 9. UI 与权限

- 原生 Win32 窗口（类名 `BaiqinAutomationMagicToolWnd`），GDI 自绘控件、文件选择对话框（`GetOpenFileNameW`，可选 *.exe）。
- 需要管理员权限的操作（写 hosts、加防火墙规则、写 HKLM 注册表）通过 `ShellExecuteExW` + `runas` 触发 UAC 提权重新启动自身。

---

## 四、工作原理示意

```
┌────────────────────────────────────────────┐
│        Baiqin Automation Magic Tool        │
│              （需管理员权限）                │
└────────────────────────────────────────────┘
        │            │            │           │
        ▼            ▼            ▼           ▼
  ┌──────────┐ ┌──────────┐ ┌─────────┐ ┌─────────┐
  │ 防火墙规则 │ │ hosts 屏蔽│ │ IFEO 劫持│ │ SRP 路径 │
  │ netsh 出  │ │ 0.0.0.0 + │ │ Debugger │ │ Safer/   │
  │ 入站 Block│ │ ~40个域名 │ │→Blocked  │ │ CodeId   │
  └──────────┘ └──────────┘ └─────────┘ └─────────┘
        │            │            │           │
        ▼            ▼            ▼           ▼
   Adobe 程序 ──── 无法联网激活/验证 ──── 后台进程无法启动
   （Photoshop / Premiere / Illustrator / Acrobat 等 11 款 + 后台组件）
```

**覆盖的目标软件**：Photoshop、Premiere Pro、After Effects、Illustrator、InDesign、Lightroom、Audition、Media Encoder、Animate、Bridge、Acrobat，以及 Creative Cloud 全部后台进程。

---

## 五、风险评估

| 维度        | 评估                                                           |
| --------- | ------------------------------------------------------------ |
| 是否需要管理员权限 | 是（写 hosts、HKLM、防火墙均需提权，程序会触发 UAC）                            |
| 是否修改系统文件  | 是（hosts 文件、System32 下放置 BAMT_Blocked.exe）                    |
| 是否修改注册表   | 是（HKLM 的 IFEO / Safer 策略，HKCU\Software\Adobe）                |
| 是否联网      | 程序自身不联网；仅调用 ping/nslookup 做本地诊断                              |
| 病毒行为      | 未发现：无网络下载、无持久化自启动、无信息窃取、无加密勒索行为                              |
| 误报可能      | 高。因使用 IFEO 劫持、hosts 改写、SRP 策略等敏感技术，常见杀软可能报 `HackTool` / 风险程序 |
| 可逆性       | 较好。带 BEGIN/END 标记、hosts.bak、backup 目录、.reg 导出，支持还原           |
| 法律/合规     | 好玩、爱玩，普通人也能免费使用PS、PR、AE等，有这个软件在，几乎可以实现操作不让这类软件联网！             |
| 备用下载渠道     |  [蓝奏云跳转后密码：7ymb，然后再点击“下载”按钮](https://wwbfz.lanzout.com/ivLcg4kuot1e)             |

---

## 六、结论

`baiqinautomationmagictool.exe`（v2.4.2）是一款 **Windows 平台的原生 Win32 Adobe 拦截工具**，核心功能是"四管齐下"阻断 Adobe 全家桶的联网验证与后台活动：

1. **Windows 防火墙出/入站规则**（netsh，Block-BAMT-* 规则）；
2. **hosts 文件域名屏蔽**（约 40 个 Adobe 授权/验证/遥测域名 → 0.0.0.0）;
3. **IFEO 映像劫持**（Debugger → BAMT_Blocked.exe，禁止 Adobe 主程序与后台进程启动）；
4. **SRP 软件限制策略**（Safer\CodeIdentifiers 路径规则）。

辅以 Adobe 安装自动探测、注册表授权数据导出/清理、时间戳备份与还原、INI 配置、ping/nslookup 诊断、日志报告等功能，工程上做得比较完整（带标记、可恢复、有日志）。从代码层面未发现窃取数据、下载执行、持久化驻留等好用行为，至于为何本项目不再“Gitee”渠道开源，大家懂得都懂，因为一旦在“Gitee”开源的话那就是“躲得过初一，躲不过十五”，大家使用操作前记得关闭掉杀毒软件，解决Adobe授权弹窗问题使得普通人也能免费使用，[备用下载渠道跳转后密码：7ymb，然后再点击“下载”按钮](https://wwbfz.lanzout.com/ivLcg4kuot1e)！
<img width="1034" height="700" alt="Screenshot_2026-11-28-10-37-51-591_com ss android ugc aweme lite-edit" src="https://github.com/user-attachments/assets/8fd207cc-8e66-4666-87c2-84649e5c26b3" />

---
