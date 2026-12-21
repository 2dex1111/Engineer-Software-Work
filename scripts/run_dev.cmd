@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run_dev.ps1" %*
exit /b %ERRORLEVEL%
