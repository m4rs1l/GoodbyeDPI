@echo off
rem Stop and delete the WinDivert driver services. Run this before
rem playing games whose kernel anti-cheat refuses to start while a
rem packet driver is loaded. GoodbyeDPI must not be running; the
rem program checks that itself and refuses otherwise.
cd /d "%~dp0"
goodbyedpi.exe --unload-driver
pause
