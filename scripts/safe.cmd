@echo off
rem GoodbyeDPI safe profile: passive DPI blocking and Host header
rem rewriting only. Does not touch unrelated traffic, UDP game
rem traffic or QUIC. Run this one by default.
cd /d "%~dp0"
goodbyedpi.exe --profile safe
pause
