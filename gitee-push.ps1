# ============================================================
# Gitee 推送通用模板（改完“人工填写”区即可直接运行）
# 文件编码：UTF-8 带 BOM，请勿用记事本另存为 ANSI，否则中文乱码
# 用法：在 PowerShell 里执行  .\gitee-push.ps1
# ============================================================

# ---------------- 人工填写区 ----------------
$项目路径 = "D:\KaiFaQu\BaiqinAutomationMagicTool"                 # 工程根目录，.sln 所在那一层
$远端名   = "gitee"                                # 远程名，保留默认即可
$仓库地址 = "https://gitee.com/baiqin1/BaiqinAutomationMagicTool"    # 换成你的仓库地址
$分支     = "master"                               # 分支名，GitHub 常为 main
$提交说明 = "柏钦自动化工具"                       # 提交信息，写清改了什么
$首次推送 = $false                                 # 该仓库第一次推送时改 $true，会绑定上游
$允许强推 = $false                                 # 远端历史与本地无关且远端无内容时，才改 $true
# -------------------------------------------

# 控制台切 UTF-8，避免中文与 git 输出乱码
try {
    [Console]::OutputEncoding = [System.Text.Encoding]::UTF8
    $OutputEncoding = [System.Text.Encoding]::UTF8
} catch { }

function Show-Step { param($text) Write-Host "`n== $text ==" -ForegroundColor Cyan }
function Show-Warn { param($text) Write-Host $text -ForegroundColor Yellow }
function Show-Info { param($text) Write-Host $text -ForegroundColor Gray }

# 1. 环境检查
Show-Step "1/6 环境检查"
if (-not (Test-Path -LiteralPath $项目路径)) { Show-Warn "路径不存在：$项目路径"; exit 1 }
Set-Location -LiteralPath $项目路径
Write-Info "当前目录：$(Get-Location)"

git --version | Out-Null
if ($LASTEXITCODE -ne 0) { Show-Warn "未检测到 git，请确认已安装并已加入 PATH"; exit 1 }

$userName = git config --global user.name
$userMail = git config --global user.email
if ([string]::IsNullOrWhiteSpace($userName)) { Show-Warn "未配置 user.name，请先执行： git config --global user.name `"你的名字`""; exit 1 }
if ([string]::IsNullOrWhiteSpace($userMail)) { Show-Warn "未配置 user.email，请先执行： git config --global user.email `"你的邮箱`""; exit 1 }
Write-Info "提交身份：$userName <$userMail>"

# 2. 本地仓库初始化（已有则跳过）
Show-Step "2/6 本地仓库"
if (-not (Test-Path -LiteralPath (Join-Path $项目路径 ".git"))) {
    git init
    git branch -M $分支
    Write-Info "已执行 git init，分支名：$分支"
} else {
    $当前分支 = git rev-parse --abbrev-ref HEAD
    Write-Info "已是 git 仓库，当前分支：$当前分支"
}

if (-not (Test-Path -LiteralPath (Join-Path $项目路径 ".gitignore"))) {
    Show-Warn "未发现 .gitignore，已按 VS 工程通用规则生成一份"
@'
.vs/
x64/
Debug/
Release/
*.obj
*.iobj
*.ipdb
*.tlog
*.res
*.recipe
*.lastbuildstate
*.pdb
*.user
*.suo
*.exe
'@ | Set-Content -LiteralPath (Join-Path $项目路径 ".gitignore") -Encoding UTF8
}

# 3. 提交本地改动
Show-Step "3/6 提交改动"
git add .
$改动 = git status --porcelain
if ($改动) {
    Write-Info "待提交文件数：$((($改动 -split "`n") | Where-Object { $_ -ne '' }).Count)"
    git commit -m $提交说明
    if ($LASTEXITCODE -ne 0) { Show-Warn "提交失败，请检查上面输出"; exit 1 }
} else {
    Write-Info "没有需要提交的改动"
}

# 4. 核对远端地址
Show-Step "4/6 远端地址"
if (-not $仓库地址.StartsWith("http")) {
    Show-Warn "仓库地址未填写，请在文件顶部人工填写区填入 https 地址"; exit 1
}
$已有远端 = git remote
if ($已有远端 -contains $远端名) {
    git remote set-url $远端名 $仓库地址
    Write-Info "已更新 $远端名 指向 $仓库地址"
} else {
    git remote add $远端名 $仓库地址
    Write-Info "已新增远端 $远端名 -> $仓库地址"
}
git remote -v | Select-String $远端名

# 5. 探测远端是否为空仓库
Show-Step "5/6 探测远端"
$远端引用 = git ls-remote $远端名 "refs/heads/$分支"
if ($远端引用) {
    $远端短号 = ($远端引用 -split "`t")[0].Substring(0, 7)
    Write-Info "远端 $分支 已存在，最新提交：$远端短号"
    Write-Info "若本地与它无共同历史，普通推送会被拒绝，需要先 pull --rebase 或允许强推"
} else {
    Write-Info "远端没有 $分支，属于空仓库"
}

# 6. 推送
Show-Step "6/6 推送"
$pushArgs = @("push")
if ($首次推送) { $pushArgs += "-u" }
if ($允许强推) {
    Show-Warn "已启用强推：远端 $分支 的历史会被本地覆盖（仅限确认远端无内容时使用）"
    $pushArgs += "-f"
}
$pushArgs += $远端名
$pushArgs += $分支
& git @pushArgs
if ($LASTEXITCODE -ne 0) {
    Show-Warn "推送失败。常见处理："
    Show-Warn "  远端有内容冲突 -> git pull --rebase $远端名 $分支 --allow-unrelated-histories"
    Show-Warn "  认证失败        -> 检查私人令牌，或 cmdkey /delete:git:https://gitee.com"
    exit 1
}

# 收尾
Show-Step "完成"
git status -sb
git log --oneline -3
Write-Host "`n仓库地址：$仓库地址" -ForegroundColor Green
