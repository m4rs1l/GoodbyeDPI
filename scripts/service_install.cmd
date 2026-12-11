@echo off
rem Install GoodbyeDPI as the auto-start Windows service with the
rem safe profile. Edit the arguments after goodbyedpi.exe in the
rem sc create line below to change the profile or options.
cd /d "%~dp0"
sc stop GoodbyeDPI
sc delete GoodbyeDPI
sc create GoodbyeDPI binPath= "\"%~dp0goodbyedpi.exe\" --profile safe" start= auto depend= BFE
sc failure GoodbyeDPI reset= 86400 actions= restart/60000/restart/60000/restart/60000
sc start GoodbyeDPI
pause
