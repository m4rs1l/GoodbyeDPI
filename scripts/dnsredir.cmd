@echo off
rem Balanced profile plus DNS redirection to a clean resolver.
rem Use on networks where blocked domains resolve to a single
rem unexpected IP (DNS redirection to a block appliance): then
rem add --dns-addr (IPv4 resolver) and --dnsv6-addr (IPv6
rem resolver). Both families must be redirected, otherwise the
rem answers from the system resolver family that was not
rem redirected win and stay poisoned. Edit the resolver
rem addresses below if needed. Where the network has no IPv6
rem transit, v6 answers stay empty and apps fall back to IPv4.
rem Note: local names that only the router DNS knows (printer
rem hostnames, LAN CNAMEs) will not resolve through the public
rem resolver while this runs.
cd /d "%~dp0"
goodbyedpi.exe --profile balanced --dns-addr 1.1.1.1 --dnsv6-addr 2606:4700:4700::1111
pause
