# Project instructions

Goal: a small Windows-first USB iPhone mirroring app with minimum end-to-end
latency, low iPhone load, and simultaneous PC-to-iPhone charging where supported
by the physical USB port. Do not claim compatibility or performance that has not
been measured.

- v0.1-alpha scope: one USB-connected, unlocked and trusted device; H.264 video only.
  Keep capture and player executables separate until an integration/licensing review.
  No network fallback, re-encoding, audio, input control, recording, automatic
  driver changes, or phone-side app. Prefer native direct D3D11VA decode.
- Keep the USB stream byte-transparent and bounded; do not discard arbitrary
  H.264 encoded packets. If backlog occurs, reconnect at a safe stream boundary.
- Do not read or export pairing records, phone UDID, serial numbers or screenshots
  in telemetry. Keep benchmark results local unless user chooses to publish.
- Changes need C++20 / MSVC Windows x64 CI, portable core unit tests; fixture tests
  must be labelled synthetic. Never report a mock as a physical-device test.
- Avoid hard-coded model whitelist or motherboard vendors. Update compatibility
  evidence in docs/COMPATIBILITY.md with specific OS/port/driver conditions.
- Record licensing and dependency revision in THIRD_PARTY.md before bundling.
  MIT applies to original code only; never import GPL code into MIT source.
- Every change should be reviewed via PR; release v0.1.0 only after Windows CI,
  end-to-end USB display on at least one actual device, and documented driver recovery.
- Keep README performance comparisons measured, with source conditions and
  uncertainty. Separate CPU % of all logical cores, GPU 3D, Video Decode, RAM and VRAM.
