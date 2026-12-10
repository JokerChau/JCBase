@echo off
rem 已废弃：请使用 PowerShell 脚本
rem powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1" test_string_double
echo deprecated: use build.ps1 (powershell -ExecutionPolicy Bypass -File build.ps1 ^<test_name^>)
exit /b 1
