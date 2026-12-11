@echo off
rem GoodbyeDPI aggressive profile: fragmentation, wrong-seq and
rem wrong-checksum fake packets, QUIC blocking. This was the default
rem behavior before the safe profile became the default. Use it when
rem safe mode does not unblock a site. Stop it before launching games
rem with kernel anti-cheat, or run unload_driver.cmd first.
cd /d "%~dp0"
goodbyedpi.exe --profile aggressive
pause
