@echo off
rem Read-only system check: driver files, service states, Secure
rem Boot and memory integrity flags, running instance. Changes
rem nothing and does not load the driver.
cd /d "%~dp0"
goodbyedpi.exe --doctor
pause
