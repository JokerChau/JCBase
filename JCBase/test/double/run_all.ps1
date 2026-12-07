# 一键跑完 test/double 下的六个模块测试
# 用法: powershell -NoProfile -ExecutionPolicy Bypass -File run_all.ps1

$here = $PSScriptRoot
$out  = 'D:\TempArea\DSHChat\double-build'
$names = @(
    'test_string_double',
    'test_mutable_string_double',
    'test_arraylist_double',
    'test_linkedlist_double',
    'test_io_double',
    'test_crazystring_double'
)

$summary = @()
foreach ($n in $names) {
    Write-Output "=================== $n ==================="
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $here 'build.ps1') $n
    if ($LASTEXITCODE -ne 0) {
        Write-Output "BUILD-FAIL $n"
        $summary += [pscustomobject]@{ Test = $n; Build = 'FAIL'; Run = '-'; Exit = '-' }
        continue
    }
    $exe = Join-Path $out "$n.exe"
    & $exe
    $code = $LASTEXITCODE
    Write-Output "EXIT $n = $code"
    $summary += [pscustomobject]@{ Test = $n; Build = 'OK'; Run = 'done'; Exit = $code }
}

Write-Output ""
Write-Output "=================== SUMMARY ==================="
$summary | Format-Table -AutoSize
