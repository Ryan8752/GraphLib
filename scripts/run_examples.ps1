#!/usr/bin/env pwsh
# =============================================================================
# 运行 gallery 与 OJ 示例，并核对样例输出。
# 用法：./scripts/run_examples.ps1 [-BuildDir build]
# 前置：先按 README 完成构建（脚本不重复编译）。
# =============================================================================
[CmdletBinding()]
param(
    [string]$BuildDir = "build"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$build = if ([System.IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $root $BuildDir }
$exeDir = Join-Path $build "Release"
if (-not (Test-Path -LiteralPath (Join-Path $exeDir "graphlib_gallery.exe"))) {
    $exeDir = $build
}

function Get-Exe([string]$name) {
    $path = Join-Path $exeDir "$name.exe"
    if (-not (Test-Path -LiteralPath $path)) {
        throw "找不到 $path，请先构建（cmake --build $build --config Release）。"
    }
    return $path
}

$gallery = Get-Exe "graphlib_gallery"
$p1007 = Get-Exe "graphlib_oj_p1007"
$p1017 = Get-Exe "graphlib_oj_p1017"

Write-Host "== gallery =="
& $gallery
if ($LASTEXITCODE -ne 0) { throw "gallery 退出码 $LASTEXITCODE" }

$samples = @(
    @{ Name = "P1007"; Exe = $p1007; Input = "examples/oj/samples/p1007_sample.in"; Expected = "examples/oj/samples/p1007_sample.out" },
    @{ Name = "P1017 (advanced)"; Exe = $p1017; Input = "examples/oj/samples/p1017_advanced_sample.in"; Expected = "examples/oj/samples/p1017_advanced_sample.out" }
)

foreach ($sample in $samples) {
    $input = Join-Path $root $sample.Input
    $expectedPath = Join-Path $root $sample.Expected
    # Windows PowerShell 5.1 在部分宿主下不会把管道输入写入原生命令的 stdin，
    # 改用标准输入重定向运行样例，保证 5.1 与 PowerShell 7 行为一致。
    $stdoutFile = [System.IO.Path]::GetTempFileName()
    $stderrFile = [System.IO.Path]::GetTempFileName()
    try {
        $process = Start-Process -FilePath $sample.Exe -RedirectStandardInput $input -RedirectStandardOutput $stdoutFile -RedirectStandardError $stderrFile -NoNewWindow -Wait -PassThru
        $actual = ((Get-Content -LiteralPath $stdoutFile) -join "`n").Trim()
    } finally {
        Remove-Item -LiteralPath $stdoutFile, $stderrFile -Force -ErrorAction SilentlyContinue
    }
    $expected = (Get-Content -LiteralPath $expectedPath -Raw).Trim()
    if ($actual -ne $expected) {
        throw "$($sample.Name) 样例不符：actual='$actual' expected='$expected'"
    }
    Write-Host "== $($sample.Name) sample: OK ($actual) =="
}

Write-Host "All examples passed."