# 用法: powershell -NoProfile -ExecutionPolicy Bypass -File build.ps1 <测试名>
# 说明: 源码在 test/double；产物和日志写到 D:\TempArea\DSHChat\double-build
#       test/double 目录对普通进程拒绝写入，所以输出不能放在那里。

$Test = $args[0]
if ([string]::IsNullOrWhiteSpace($Test)) {
    Write-Output 'usage: build.ps1 <test_name>'
    exit 2
}

$gcc   = 'E:\ProEnvironments\CCppEn\mingw64-16.1.0\mingw64\bin\gcc.exe'
$here  = $PSScriptRoot
$root  = Split-Path -Parent (Split-Path -Parent $here)
$out   = 'D:\TempArea\DSHChat\double-build'
if (-not (Test-Path $out)) { New-Item -ItemType Directory -Path $out | Out-Null }

$exe = Join-Path $out "$Test.exe"
$log = Join-Path $out "$Test.build.log"

$srcs = @(
    (Join-Path $here "$Test.c"),
    (Join-Path $here 'double_check.c'),
    (Join-Path $root 'JCBase\JC_String.c'),
    (Join-Path $root 'JCBase\JC_MutableString.c'),
    (Join-Path $root 'JCBase\JC_ArrayList.c'),
    (Join-Path $root 'JCBase\JC_LinkedList.c'),
    (Join-Path $root 'JCBase\JC_crazyString.c'),
    (Join-Path $root 'JCBase\JC_IO.c')
)

& $gcc -std=c11 -O1 -g '-DJCBASE_STATIC' `
    '-I' (Join-Path $root 'JCBase') `
    '-I' (Join-Path $root 'test') `
    '-I' $here `
    $srcs `
    '-Wl,--wrap=malloc' '-Wl,--wrap=calloc' '-Wl,--wrap=realloc' '-Wl,--wrap=free' `
    '-o' $exe *> $log

$code = $LASTEXITCODE
if ($code -ne 0) {
    Get-Content $log | Select-Object -First 30
}
exit $code
