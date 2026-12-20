# RGL HDD Optimizer PS3 — 0.1.4 Auto

[Polski](README.pl.md) · [Hardware validation](VALIDATION.md) · [SHA-256](SHA256SUMS)

A native homebrew utility for an internal SATA HDD on PlayStation 3. It reads ATA IDENTIFY and selected SMART attributes and can request APM 254, a performance-oriented policy that may reduce unnecessary head parking. It does not guarantee that the heads never park, set a specific parking timer, or repair a damaged disk.

## Download and compatibility

- [Manual dashboard 0.1.3 (PKG)](RGL-HDD-Optimizer-PS3-0.1.3.pkg) — RGLHD0003.
- [Autonomous helper 0.1.4 (PKG)](RGL-HDD-Optimizer-PS3-0.1.4-auto.pkg) — RGLHD0004.
- [Boot script](auto-apm-boot.bat), [enable token](auto.enabled.template), [example autoexec](autoexec.example.bat).

**Experimental, hardware-qualified on one configuration only:** PS3 Pro V4, CFW 4.93 CEX, Cobra 8.5, webMAN MOD 1.47.50c Full, HGST HTS721010A9E630 HDD with original APM 128. Other HDD models are refused for writes. HEN, other firmware and cold power-off/on are not independently qualified. Raw ATA access can freeze a PS3. Back up important data first; do not use on a failing drive.

## One-time setup (opt-in)

1. Install both PKGs using the console package manager. Verify checksums. Launch the manual dashboard, authorize the read, confirm supported drive and baseline APM 128, then explicitly select the optimization and confirm both warnings. This creates a device-bound original.bin backup. Do not copy this backup from another drive.
2. Using a local file manager or webMAN file tools, copy auto-apm-boot.bat to /dev_hdd0/game/RGLHD0004/USRDIR/auto-apm-boot.bat. Copy auto.enabled.template to /dev_hdd0/game/RGLHD0003/USRDIR/auto.enabled (exact bytes, LF ending). This token opts in to automatic reapplication; never include it in a default installation.
3. Back up any existing /dev_hdd0/autoexec.bat. If none exists, copy autoexec.example.bat to that location. Otherwise append the following lines after the existing startup tasks, preserving CRLF and a line break before the appended lines. Do not overwrite another application's startup file:
   
       wait xmb
       wait 45
       call /dev_hdd0/game/RGLHD0004/USRDIR/auto-apm-boot.bat

   Ensure that webMAN MOD executes its local autoexec script at boot and that the app_home/PS3_GAME launch icon is available. The tested console used an existing 35-second menu initialization followed by a 10-second delay. The example is not independently qualified on a fresh installation.
4. Restart from idle XMB, leave the controller untouched, and let the local helper run and exit. Read auto.log and auto-launch.log in RGLHD0003/USRDIR. Confirm a fresh AUTO VERIFIED APM=254 or AUTO NOOP: fresh IDENTIFY APM=254 and AUTO EXIT complete. It requires no network or other device after setup.

## Safeguards and removal

Holding L1 at script entry skips that attempt. Existing auto.pending, auto.running or pending.lock prevents retries. The helper checks the saved original level, disk identity, supported HDD and SMART before writing. It writes only ATA SET FEATURES APM once, then re-reads IDENTIFY. If already 254 it does not write. If there is a lock, a freeze or an unverified result, stop and inspect logs; do not blindly remove markers or retry.

To disable, while idle and with no running operation, rename auto.enabled and remove only the appended autoexec lines (or restore your own backup if unchanged since setup). Restore the original profile with the manual app if desired; uninstalling does not itself restore APM. Back up original.bin privately. Never publish disk fingerprints or raw console captures.

## Build and attribution

Source for the exact manual and helper executables is in manual/ and auto/. Clone https://github.com/lucasdaddiego/ps3gfx.git at commit 047e850cff3ef438a20e95a157d777f513e65b42 into ps3gfx/ beside those directories. Build its static library according to its README using PSL1GHT. Set PS3DEV and run sh build.sh in each component directory. Toolchain and graphics library are external prerequisites. MIT project and graphics library; font and icon dependencies have separate licenses in licenses/. ATA transport reference: [PS3 Health](https://github.com/lucasdaddiego/ps3-health) and Linux ps3disk documentation. No proprietary game data or console-specific backup is distributed.

The two PKGs are the tested compilation outputs. Installation alone does not enable autostart; the one-time setup above is required.
