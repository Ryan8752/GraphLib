# 构建并运行 graphlib 的全部测试（Windows PowerShell）。
# 用法：
#   .\scripts\run_tests.ps1
#   .\scripts\run_tests.ps1 -BuildType Debug -Jobs 4
#   .\scripts\run_tests.ps1 -R core        # 额外参数传给 ctest
[CmdletBinding()]
param(
    [string]$BuildDir = "",
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$BuildType = "Release",
    [int]$Jobs = 0,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$CtestArgs = @()
)

$ErrorActionPreference = "Stop"

# 让 MSBuild / PowerShell 的中文日志统一使用 UTF-8，避免部分控制台在 GBK/UTF-8
# 混用下把 MSBuild 输出显示成乱码。非控制台宿主不支持重设编码时忽略即可。
try {
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [Console]::OutputEncoding = $utf8NoBom
    $OutputEncoding = $utf8NoBom
} catch {
}

$rootDir = Split-Path -Parent $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($BuildDir)) {
    $BuildDir = Join-Path $rootDir "build"
}

function Find-Tool {
    param([Parameter(Mandatory = $true)][string]$Name)

    # 部分环境（如 GitHub Windows runner 装有 Strawberry Perl）会在 PATH 中提供
    # 多个同名工具；此时 Get-Command 返回数组，直接取 .Source 会得到空格拼接的
    # 多个路径。这里显式取第一个匹配项，保持与命令行 PATH 优先级一致。
    $commands = @(Get-Command $Name -CommandType Application -ErrorAction SilentlyContinue)
    if ($commands.Count -gt 0) {
        return $commands[0].Source
    }

    $programFilesX86 = ${env:ProgramFiles(x86)}
    if ($programFilesX86) {
        $vswhere = Join-Path $programFilesX86 "Microsoft Visual Studio\Installer\vswhere.exe"
        if (Test-Path -LiteralPath $vswhere) {
            $installRoots = & $vswhere -latest -products "*" -property installationPath
            foreach ($installRoot in $installRoots) {
                $candidate = Join-Path $installRoot "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\$Name.exe"
                if (Test-Path -LiteralPath $candidate) {
                    return $candidate
                }
            }
        }
    }

    throw "$Name not found. Install CMake >= 3.16, or run this script from a Developer PowerShell."
}

$cmake = Find-Tool "cmake"
$ctestCandidate = Join-Path (Split-Path -Parent $cmake) "ctest.exe"
if (Test-Path -LiteralPath $ctestCandidate) {
    $ctest = $ctestCandidate
} else {
    $ctest = Find-Tool "ctest"
}

Push-Location $rootDir
try {
    Write-Host "== configure ($BuildType) =="
    # Windows 默认使用 Visual Studio 多配置生成器；构建配置由 --config 控制，
    # 不传 CMAKE_BUILD_TYPE，避免 CMake 报“变量未被使用”。
    & $cmake -S . -B $BuildDir
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configure failed with exit code $LASTEXITCODE"
    }

    Write-Host "== build =="
    $buildArgs = @("--build", $BuildDir, "--config", $BuildType)
    if ($Jobs -gt 0) {
        $buildArgs += @("--parallel", "$Jobs")
    } else {
        $buildArgs += "--parallel"
    }
    & $cmake @buildArgs
    if ($LASTEXITCODE -ne 0) {
        throw "CMake build failed with exit code $LASTEXITCODE"
    }

    Write-Host "== test =="
    Push-Location $BuildDir
    try {
        & $ctest --output-on-failure -C $BuildType @CtestArgs
        if ($LASTEXITCODE -ne 0) {
            throw "ctest failed with exit code $LASTEXITCODE"
        }
    } finally {
        Pop-Location
    }
} finally {
    Pop-Location
}

Write-Host "All tests passed."
