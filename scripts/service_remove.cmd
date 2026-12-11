@echo off
rem Remove the GoodbyeDPI service and unload the WinDivert driver
rem services. After this, no packet driver stays loaded.
cd /d "%~dp0"
sc stop GoodbyeDPI
sc delete GoodbyeDPI
goodbyedpi.exe --unload-driver
pause
