# Issue triage ledger

Status of every upstream open issue at fork base `f593a27`, as addressed by this fork.
Upstream tracker: https://github.com/ValdikSS/GoodbyeDPI/issues
Fork changes are local until pushed; statuses describe this fork's code, not upstream.

## Fixed in fork (9)

Code or script changes in this fork, with tests or live verification noted per item.

- #203 (https://github.com/ValdikSS/GoodbyeDPI/issues/203) Filters reopen after receive failure; service accepts power events and reopens filters on resume.
- #266 (https://github.com/ValdikSS/GoodbyeDPI/issues/266) Blacklist files are reloaded automatically when their mtime changes (checked every 10 s in the receive loop).
- #492 (https://github.com/ValdikSS/GoodbyeDPI/issues/492) service_install script creates the service with depend= BFE.
- #535 (https://github.com/ValdikSS/GoodbyeDPI/issues/535) All bundle scripts use CRLF line endings.
- #559 (https://github.com/ValdikSS/GoodbyeDPI/issues/559) Include guards added to all first-party headers; verified by tests/test_headers.c double-include compile.
- #572 (https://github.com/ValdikSS/GoodbyeDPI/issues/572) service_remove script stops/deletes the service and runs --unload-driver for the driver services.
- #650 (https://github.com/ValdikSS/GoodbyeDPI/issues/650) DNS retransmits with the same source port are no longer dropped (idempotent conntrack); query classification requires QDCOUNT=1; verbose errors print IPs. Covered by tests/test_dnsredir.c.
- #770 (https://github.com/ValdikSS/GoodbyeDPI/issues/770) Signal handler rewritten: sig_atomic_t flag, no exit() in handler, console-close handled, clean shutdown path.
- #786 (https://github.com/ValdikSS/GoodbyeDPI/issues/786) Single-instance guard per instance name (second copy exits with a message); service install script now sets SCM failure restart actions.

## Mitigated / diagnosable in fork (31)

The fork reduces impact or makes the cause visible (--doctor, safe defaults, profiles); the root cause itself sits in the environment or ISP.

- #88 (https://github.com/ValdikSS/GoodbyeDPI/issues/88) Hotspot forwarding traffic is captured like local traffic (WinDivert NETWORK layer cannot distinguish it). Needs a traffic dump to go further; no repro available here.
- #117 (https://github.com/ValdikSS/GoodbyeDPI/issues/117) Aggressive legacy scripts could kill connectivity on some machines; the fork default is the safe profile.
- #154 (https://github.com/ValdikSS/GoodbyeDPI/issues/154) Mobile-hotspot cases are usually DNS redirection by the carrier resolver; use --dns-addr/--dnsv6-addr (dnsredir.cmd).
- #156 (https://github.com/ValdikSS/GoodbyeDPI/issues/156) Custom RST IP IDs are supported with --ip-id (existing option); passive filter range is unchanged.
- #287 (https://github.com/ValdikSS/GoodbyeDPI/issues/287) Fake SNI is possible with --fake-with-sni plus a fake-sending option; see README. Structural SNI parsing now also determines where fragmentation can be placed.
- #295 (https://github.com/ValdikSS/GoodbyeDPI/issues/295) Windows Update breakage class was tied to aggressive modes; safe profile (default) does not fragment or fake packets.
- #304 (https://github.com/ValdikSS/GoodbyeDPI/issues/304) Retransmit/lag class tied to aggressive modes; safe profile (default) does not fragment or send fakes, balanced caps payload size.
- #326 (https://github.com/ValdikSS/GoodbyeDPI/issues/326) Service now reports START_PENDING until filters are active and failures exit immediately instead of sleeping; residual 1067 cases are crash paths outside this code.
- #328 (https://github.com/ValdikSS/GoodbyeDPI/issues/328) Client launchers (Steam/Uplay) class was tied to aggressive modes; safe profile (default) does not fragment or fake packets.
- #330 (https://github.com/ValdikSS/GoodbyeDPI/issues/330) TLS SNI extraction now walks the ClientHello extension structure (utils/tls_sni.c, tests/test_tls_sni.c) instead of a byte scan, which misread large post-quantum key shares. TCP-stream reassembly for ClientHellos split across segments remains unimplemented.
- #460 (https://github.com/ValdikSS/GoodbyeDPI/issues/460) The executable manifest already requires administrator privileges; elevation is enforced by Windows at launch.
- #481 (https://github.com/ValdikSS/GoodbyeDPI/issues/481) Effective settings are printed at startup including the active profile name; first-set fragmentation size still wins by design (warning printed).
- #521 (https://github.com/ValdikSS/GoodbyeDPI/issues/521) Networks that redirect DNS to a block appliance (the Turkish Discord case) need --dns-addr plus --dnsv6-addr on top of a desync profile; covered by dnsredir.cmd and README.
- #531 (https://github.com/ValdikSS/GoodbyeDPI/issues/531) --doctor (doctor.cmd) performs read-only connection-state checks after launch without changing system state.
- #554 (https://github.com/ValdikSS/GoodbyeDPI/issues/554) Low upload speed class was tied to fake resending and fragmentation; safe profile does not send fake packets.
- #611 (https://github.com/ValdikSS/GoodbyeDPI/issues/611) Random disconnections: aggressive default removed; balanced profile adds --max-payload 1200 to skip bulk-transfer packets.
- #619 (https://github.com/ValdikSS/GoodbyeDPI/issues/619) Playback stalls class was tied to fragmentation; safe profile (default) does not fragment.
- #655 (https://github.com/ValdikSS/GoodbyeDPI/issues/655) Error 1058 (service disabled): doctor prints service start type for BFE/WinDivert/GoodbyeDPI.
- #678 (https://github.com/ValdikSS/GoodbyeDPI/issues/678) Error 1326 (bad service account): doctor prints the service account name from the service config.
- #685 (https://github.com/ValdikSS/GoodbyeDPI/issues/685) Startup failures now exit immediately with the WinDivert error and doctor guidance instead of a silent hang/close loop.
- #707 (https://github.com/ValdikSS/GoodbyeDPI/issues/707) Error 433 (stale driver registration): doctor prints the registered driver path and verifies the file exists.
- #719 (https://github.com/ValdikSS/GoodbyeDPI/issues/719) Driver load blocked (1275): doctor reports Secure Boot and HVCI/blocklist flags. Cause is platform policy, not this code.
- #747 (https://github.com/ValdikSS/GoodbyeDPI/issues/747) Adapter-specific interference (for example vendor network software) is diagnosable: doctor lists adapters and their DNS servers.
- #769 (https://github.com/ValdikSS/GoodbyeDPI/issues/769) Error paths reworked: no sleep-then-exit, filter reopen with bounded retries, doctor explains filter-open errors 2/654/1275/1753/577.
- #788 (https://github.com/ValdikSS/GoodbyeDPI/issues/788) Local DNS names do not resolve through a public resolver while dnsredir runs; documented in dnsredir.cmd comments.
- #791 (https://github.com/ValdikSS/GoodbyeDPI/issues/791) Occasional delay on blocked sites: aggressive default removed; safe profile leaves non-blocked traffic untouched.
- #805 (https://github.com/ValdikSS/GoodbyeDPI/issues/805) Post-upgrade driver registration problems are covered by doctor service/path checks.
- #815 (https://github.com/ValdikSS/GoodbyeDPI/issues/815) EXE-directory DLL search keeps exe/dll/sys together, and --doctor reports the exact driver path the service will use before startup.
- #847 (https://github.com/ValdikSS/GoodbyeDPI/issues/847) Error 1058 (service disabled): doctor prints service start type for BFE/WinDivert/GoodbyeDPI.
- #848 (https://github.com/ValdikSS/GoodbyeDPI/issues/848) Same DNS-redirection class as the Turkish Discord case; use dnsredir.cmd guidance. Not live-tested on this network.
- #853 (https://github.com/ValdikSS/GoodbyeDPI/issues/853) Mobile-hotspot cases are usually DNS redirection by the carrier resolver; use --dns-addr/--dnsv6-addr (dnsredir.cmd).

## Not fixable in this codebase (20)

Upstream driver, anti-cheat, signing or architectural limits. Workarounds are noted where they exist.

- #108 (https://github.com/ValdikSS/GoodbyeDPI/issues/108) Architectural: the NETWORK-layer filter also sees traffic destined into VPN tunnels. Per-process or per-interface exclusion needs a different capture layer.
- #148 (https://github.com/ValdikSS/GoodbyeDPI/issues/148) Kernel anti-cheat detects the WinDivert driver service presence. Mitigation: stop the service and run --unload-driver before playing.
- #172 (https://github.com/ValdikSS/GoodbyeDPI/issues/172) Kernel anti-cheat detects the WinDivert driver service presence. Mitigation: stop the service and run --unload-driver before playing.
- #255 (https://github.com/ValdikSS/GoodbyeDPI/issues/255) Antivirus heuristic on an unsigned binary. Resolution requires signed releases (certificate), out of scope here.
- #283 (https://github.com/ValdikSS/GoodbyeDPI/issues/283) Game anti-cheat/network conflict class; no code path in this tool can be proven from the report. Use safe profile and unload the driver before playing.
- #291 (https://github.com/ValdikSS/GoodbyeDPI/issues/291) Game/torrent traffic conflict class; safe profile does not touch non-80/443 or UDP traffic. Needs per-case dumps.
- #488 (https://github.com/ValdikSS/GoodbyeDPI/issues/488) Blue screen originates in WinDivert.sys itself (labeled not our bug upstream). Fork now bundles WinDivert 2.2.2-A; vendor driver bugs remain upstream.
- #509 (https://github.com/ValdikSS/GoodbyeDPI/issues/509) Blue screen originates in WinDivert.sys itself. Fork now bundles WinDivert 2.2.2-A; vendor driver bugs remain upstream.
- #536 (https://github.com/ValdikSS/GoodbyeDPI/issues/536) Architectural: the NETWORK-layer filter also sees traffic destined into VPN tunnels. Per-process or per-interface exclusion needs a different capture layer.
- #556 (https://github.com/ValdikSS/GoodbyeDPI/issues/556) Tied to the WinDivert driver (labeled windivert upstream); capture-mode conflicts are driver-level.
- #569 (https://github.com/ValdikSS/GoodbyeDPI/issues/569) Architectural: the NETWORK-layer filter also sees traffic destined into VPN tunnels. Per-process or per-interface exclusion needs a different capture layer.
- #607 (https://github.com/ValdikSS/GoodbyeDPI/issues/607) Architectural: the NETWORK-layer filter also sees traffic destined into VPN tunnels. Per-process or per-interface exclusion needs a different capture layer.
- #662 (https://github.com/ValdikSS/GoodbyeDPI/issues/662) OpenVPN-over-TCP conflict is architectural (same capture layer sees tunnel traffic); needs per-case dumps to go further.
- #677 (https://github.com/ValdikSS/GoodbyeDPI/issues/677) Known upstream interference (documented in upstream README): start the trading software before GoodbyeDPI.
- #708 (https://github.com/ValdikSS/GoodbyeDPI/issues/708) Blue screen originates in WinDivert.sys itself. Fork now bundles WinDivert 2.2.2-A; vendor driver bugs remain upstream.
- #794 (https://github.com/ValdikSS/GoodbyeDPI/issues/794) Coexistence with another WFP driver (Portmaster) is driver-level; no code change available here beyond unload guidance.
- #810 (https://github.com/ValdikSS/GoodbyeDPI/issues/810) Architectural: the NETWORK-layer filter also sees traffic destined into VPN tunnels. Per-process or per-interface exclusion needs a different capture layer.
- #818 (https://github.com/ValdikSS/GoodbyeDPI/issues/818) Blue screen originates in WinDivert.sys itself. Fork now bundles WinDivert 2.2.2-A; vendor driver bugs remain upstream.
- #845 (https://github.com/ValdikSS/GoodbyeDPI/issues/845) Easy Anti-Cheat closes the program when it detects the loaded WinDivert driver. Hiding a loaded driver from anti-cheat is out of scope; --unload-driver removes the driver services before playing.
- #846 (https://github.com/ValdikSS/GoodbyeDPI/issues/846) Easy Anti-Cheat detects the loaded WinDivert driver (and banned the reporter for running it during play). Only mitigation is unloading the driver before launching the game.

## Out of scope for this fork (70)

Features, other platforms, or separate projects. Recorded so they are not mistaken for bugs.

- #22 (https://github.com/ValdikSS/GoodbyeDPI/issues/22) Installer wizard is a separate product surface (GUI/installer project).
- #23 (https://github.com/ValdikSS/GoodbyeDPI/issues/23) Graphical control interface is a separate project (upstream-style GUI wrappers exist).
- #24 (https://github.com/ValdikSS/GoodbyeDPI/issues/24) Doctor mode covers local preflight; per-site bypass verification needs network probes per ISP and is not a library feature.
- #25 (https://github.com/ValdikSS/GoodbyeDPI/issues/25) Update checking belongs to release infrastructure, not the packet filter.
- #26 (https://github.com/ValdikSS/GoodbyeDPI/issues/26) Funding application; not a code issue.
- #28 (https://github.com/ValdikSS/GoodbyeDPI/issues/28) Most options are already independently combinable; a preset/profile system was added in this fork (--profile).
- #40 (https://github.com/ValdikSS/GoodbyeDPI/issues/40) Tray UI is a separate GUI project.
- #42 (https://github.com/ValdikSS/GoodbyeDPI/issues/42) Upstream umbrella to-do list; items are tracked individually.
- #50 (https://github.com/ValdikSS/GoodbyeDPI/issues/50) Collection of questions, no actionable defect.
- #60 (https://github.com/ValdikSS/GoodbyeDPI/issues/60) Policy-based routing needs a different capture/routing architecture.
- #62 (https://github.com/ValdikSS/GoodbyeDPI/issues/62) A Linux version needs a Linux packet engine (this fork is the Windows/WinDivert line).
- #63 (https://github.com/ValdikSS/GoodbyeDPI/issues/63) New DPI evasion research per DPI vendor; use profiles/dnsredir guidance and report dumps per network.
- #80 (https://github.com/ValdikSS/GoodbyeDPI/issues/80) Vendoring WinDivert as a submodule is a build-layout preference; CI currently pins the exact upstream zip by SHA-256.
- #81 (https://github.com/ValdikSS/GoodbyeDPI/issues/81) Argument parsing uses getopt_long; replacing it is churn without behavior change.
- #96 (https://github.com/ValdikSS/GoodbyeDPI/issues/96) Selective application already exists in inverse form: --blacklist applies tricks only to listed hosts. A true invert mode is a feature decision, not a bugfix.
- #124 (https://github.com/ValdikSS/GoodbyeDPI/issues/124) Technique request (active RST/SNI reset injection); not implemented upstream either.
- #131 (https://github.com/ValdikSS/GoodbyeDPI/issues/131) HTTP formatting tweak request; no defect demonstrated.
- #133 (https://github.com/ValdikSS/GoodbyeDPI/issues/133) IP-based selective application is a feature request; host-based --blacklist exists.
- #138 (https://github.com/ValdikSS/GoodbyeDPI/issues/138) ARM/ARM64/Linux builds need other drivers/engines (no WinDivert ARM64 driver exists).
- #155 (https://github.com/ValdikSS/GoodbyeDPI/issues/155) No ARM64 WinDivert driver exists (waiting on upstream driver).
- #157 (https://github.com/ValdikSS/GoodbyeDPI/issues/157) Documentation gap; fork README now covers profiles, doctor and DNS-redirection networks generically.
- #174 (https://github.com/ValdikSS/GoodbyeDPI/issues/174) Package-manager publishing (Scoop) is release infrastructure, depends on signed releases.
- #181 (https://github.com/ValdikSS/GoodbyeDPI/issues/181) Proxy mode is a different operating mode (userspace proxy), not a packet-filter feature.
- #188 (https://github.com/ValdikSS/GoodbyeDPI/issues/188) SNI spoiling exists via --fake-with-sni; ESNI/ECH encryption itself is a client/TLS feature.
- #205 (https://github.com/ValdikSS/GoodbyeDPI/issues/205) Package-manager publishing (winget/choco/scoop) is release infrastructure, depends on signed releases.
- #253 (https://github.com/ValdikSS/GoodbyeDPI/issues/253) Torrent-throttling circumvention is a different DPI behavior; not addressed by SNI desync.
- #262 (https://github.com/ValdikSS/GoodbyeDPI/issues/262) Block-checker integration is a separate tool surface; doctor covers local checks.
- #271 (https://github.com/ValdikSS/GoodbyeDPI/issues/271) Selective application exists as --blacklist; invert semantics are a feature decision.
- #276 (https://github.com/ValdikSS/GoodbyeDPI/issues/276) UDP desync beyond QUIC-drop is a technique extension (zapret-class engine), out of scope here.
- #289 (https://github.com/ValdikSS/GoodbyeDPI/issues/289) Tor-specific blocking avoidance is out of scope for the packet filter.
- #303 (https://github.com/ValdikSS/GoodbyeDPI/issues/303) External repository promotion; not a code issue.
- #308 (https://github.com/ValdikSS/GoodbyeDPI/issues/308) macOS version needs a macOS packet engine.
- #321 (https://github.com/ValdikSS/GoodbyeDPI/issues/321) Alternative-project promotion; not a code issue.
- #324 (https://github.com/ValdikSS/GoodbyeDPI/issues/324) Tray UI is a separate GUI project.
- #331 (https://github.com/ValdikSS/GoodbyeDPI/issues/331) Virtual TUN support needs a different capture architecture.
- #365 (https://github.com/ValdikSS/GoodbyeDPI/issues/365) Service install script exists (service_install.cmd, country-neutral).
- #367 (https://github.com/ValdikSS/GoodbyeDPI/issues/367) Auto-selecting fragmentation per network needs active probing research; profiles are the current answer.
- #368 (https://github.com/ValdikSS/GoodbyeDPI/issues/368) Auto-TTL user settings exist via --auto-ttl ranges.
- #369 (https://github.com/ValdikSS/GoodbyeDPI/issues/369) Dynamic fragmentation needs probing research; fixed profiles are the current answer.
- #374 (https://github.com/ValdikSS/GoodbyeDPI/issues/374) Selective application exists as --blacklist; invert semantics are a feature decision.
- #378 (https://github.com/ValdikSS/GoodbyeDPI/issues/378) Informational thread (YouTube throttling FAQ), no code defect.
- #380 (https://github.com/ValdikSS/GoodbyeDPI/issues/380) File logging for service mode is a feature; console output exists in console mode. Not implemented in this fork pass.
- #408 (https://github.com/ValdikSS/GoodbyeDPI/issues/408) Proxy-browser breakage needs per-case dumps; browsers using explicit proxies send traffic to the proxy host, which this filter still processes.
- #419 (https://github.com/ValdikSS/GoodbyeDPI/issues/419) General usability improvements; doctor/profiles/scripts address the reported pain points.
- #435 (https://github.com/ValdikSS/GoodbyeDPI/issues/435) Thanks/donations request; not a code issue.
- #489 (https://github.com/ValdikSS/GoodbyeDPI/issues/489) Repository layout preference; build artifacts are gitignored and CI separates build outputs.
- #494 (https://github.com/ValdikSS/GoodbyeDPI/issues/494) Running on a network gateway needs a Linux/router build.
- #538 (https://github.com/ValdikSS/GoodbyeDPI/issues/538) System-proxy usage is a proxy-mode feature decision.
- #560 (https://github.com/ValdikSS/GoodbyeDPI/issues/560) Troubleshooting list is covered generically by --doctor output and README fork notes.
- #573 (https://github.com/ValdikSS/GoodbyeDPI/issues/573) Raw-IP protocol observation; informational, no defect demonstrated.
- #574 (https://github.com/ValdikSS/GoodbyeDPI/issues/574) A fully proper RST filter is an upstream enhancement; passive filter plus reopen-on-error covers the failure mode partially.
- #575 (https://github.com/ValdikSS/GoodbyeDPI/issues/575) Per-list option sets are a large feature; single-profile runs remain the supported model.
- #586 (https://github.com/ValdikSS/GoodbyeDPI/issues/586) Empty report; no actionable content.
- #587 (https://github.com/ValdikSS/GoodbyeDPI/issues/587) Empty report; no actionable content.
- #588 (https://github.com/ValdikSS/GoodbyeDPI/issues/588) Delete request; housekeeping.
- #599 (https://github.com/ValdikSS/GoodbyeDPI/issues/599) Empty report (‘Error’ with no details); no actionable content.
- #610 (https://github.com/ValdikSS/GoodbyeDPI/issues/610) Download-manager compatibility needs per-case dumps.
- #670 (https://github.com/ValdikSS/GoodbyeDPI/issues/670) Discord voice over UDP needs UDP desync (see UDP bypass class); TCP ClientHello handling does not apply.
- #693 (https://github.com/ValdikSS/GoodbyeDPI/issues/693) UDP/WebRTC bypass needs a UDP desync engine; out of scope here.
- #709 (https://github.com/ValdikSS/GoodbyeDPI/issues/709) Automatic parameter selection needs probing research; profiles are the current answer.
- #720 (https://github.com/ValdikSS/GoodbyeDPI/issues/720) Homograph/similar-symbol domain matching is a matching enhancement; no defect in current exact/suffix matching (covered by tests).
- #726 (https://github.com/ValdikSS/GoodbyeDPI/issues/726) No ARM64 WinDivert driver exists.
- #735 (https://github.com/ValdikSS/GoodbyeDPI/issues/735) DoH/DoT support lives in client applications; --dns-addr covers plain-DNS redirection to a clean resolver.
- #740 (https://github.com/ValdikSS/GoodbyeDPI/issues/740) Gating DNS redirection by blacklist membership is a feature; current dnsredir applies to all DNS while enabled (documented tradeoff).
- #745 (https://github.com/ValdikSS/GoodbyeDPI/issues/745) Per-process selection needs the socket layer or process-aware filtering; NETWORK layer has no process identity.
- #758 (https://github.com/ValdikSS/GoodbyeDPI/issues/758) Alternative driver rewrite (WinpkFilter/NDIS) is a separate backend project.
- #842 (https://github.com/ValdikSS/GoodbyeDPI/issues/842) Country support request with no network details; use profiles + dnsredir + doctor guidance and report dumps.
- #844 (https://github.com/ValdikSS/GoodbyeDPI/issues/844) Personal-name report with no defect content.
- #849 (https://github.com/ValdikSS/GoodbyeDPI/issues/849) Unblock request without network details; use profiles + dnsredir + doctor guidance.
- #850 (https://github.com/ValdikSS/GoodbyeDPI/issues/850) Unblock request without network details; use profiles + dnsredir + doctor guidance.

## Needs reproduction evidence (10)

Cannot be confirmed or fixed without data from the affected network/machine. Fork guidance applies meanwhile.

- #236 (https://github.com/ValdikSS/GoodbyeDPI/issues/236) Labeled not our bug upstream (0.2.1-era streaming regression); not reproduced on current code.
- #242 (https://github.com/ValdikSS/GoodbyeDPI/issues/242) 100% CPU report is from 0.2.1 (2022). Current receive loop blocks in WinDivertRecv with no polling loop; process working set measured at 6 MB. Perf-counter API is broken on the test machine (error c0000bb8), so no CPU% figure could be taken here.
- #254 (https://github.com/ValdikSS/GoodbyeDPI/issues/254) ISP-specific report (MGTS); needs that network's dumps. Apply doctor + profiles + dnsredir ladder.
- #285 (https://github.com/ValdikSS/GoodbyeDPI/issues/285) Domain-auth breakage may be a WinDivert driver issue; fork now bundles WinDivert 2.2.2-A (upstream suggested testing passthru on 2.2.2). Needs a domain-joined machine to prove.
- #290 (https://github.com/ValdikSS/GoodbyeDPI/issues/290) ISP-specific (Rostelecom vs GitLab) TLS interop report; needs dumps from that network.
- #296 (https://github.com/ValdikSS/GoodbyeDPI/issues/296) Intermittent name-resolution errors; could not be reproduced here. DNS redirection mode changes resolution paths; documented tradeoff.
- #297 (https://github.com/ValdikSS/GoodbyeDPI/issues/297) Generic DNS redirect error report; concrete failure mode addressed in #650. Needs specifics to go further.
- #452 (https://github.com/ValdikSS/GoodbyeDPI/issues/452) Network- or reporter-specific; apply doctor checks, profile ladder and dnsredir guidance, and attach dumps to go further.
- #620 (https://github.com/ValdikSS/GoodbyeDPI/issues/620) ISP-specific DNS-redirect inconsistency (Dom.ru); same class as the documented DNS-redirection networks. Needs that ISP's resolver answers.
- #778 (https://github.com/ValdikSS/GoodbyeDPI/issues/778) Network- or reporter-specific; apply doctor checks, profile ladder and dnsredir guidance, and attach dumps to go further.
