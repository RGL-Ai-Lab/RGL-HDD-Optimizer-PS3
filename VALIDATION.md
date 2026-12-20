# Hardware validation — 20 December 2026

Scope: HGST HTS721010A9E630, PS3 Pro V4, CFW 4.93 CEX / Cobra 8.5 / webMAN MOD 1.47.50c Full.

- Manual APM setting and saved baseline 128: PASS.
- Helper fresh IDENTIFY at 254, no additional ATA write: PASS.
- Helper native write 128 → 254, return code zero, verified by fresh IDENTIFY: PASS.
- Local webMAN autoexec-triggered native helper after full hardware restart: PASS, repeated in two separate controlled restart trials.
- Return to XMB and absence of pending/running/journal guards: PASS.
- Installed EBOOTs matched the build stage byte-for-byte, with only 16 trailing zero bytes of installation padding in each.
- No external launch service was used during the two restart trials.
- Cold power-off/on: not independently verified; other HDD/CFW/HEN combinations: not qualified.
- A separate manually triggered local test did not launch the helper in one attempt; it stopped with auto.pending, no ATA journal/running lock. The test marker was archived after inspection before the repeat hardware restart. Do not interpret this as guaranteed startup across all XMB conditions.

Sanitized excerpt from the last controlled restart:
```
AUTO START UI
AUTO begin (fresh IDENTIFY/SMART)
AUTO current APM=128
AUTO SET FEATURES attempt 128 -> 254
AUTO SET FEATURES rc=0x00000000 status=0x0
AUTO VERIFY IDENTIFY begin
AUTO VERIFIED APM=254
AUTO EXIT begin
AUTO EXIT complete
```

The boot script invokes the helper after the existing XMB menu initialization. The packages are opt-in, not a fully automated installer. No claim is made about a particular reduction in head parking without a long-term SMART 193 comparison.
