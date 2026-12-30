# Compatibility matrix

**No physical devices have been tested for this initial alpha source.**
All entries below are test candidates; not advertised support.

| Candidate | Status | Notes |
|---|---|---|
| iPhone 15 and later, USB-C | Experimental | Prioritize ordinary USB 2 and USB 3 devices, on multiple iOS versions |
| Lightning iPhones (14 and earlier) | Experimental | Data-capable USB to Lightning cable, no separate implementation assumed |
| USB-C iPad | Experimental | Same mechanism if available |
| Windows 11 x64 | Target | Verify build and clean driver setup |
| Windows 10 x64 / ARM64 | Not tested, out of initial release gate | Consider only after Windows 11 validation |
| AMD / Intel host, all major motherboard vendors | Experimental | USB controller, port and driver govern compatibility |
| AMD Radeon / NVIDIA / Intel graphics | Experimental | D3D11 renderer + D3D11VA; actual negotiated decoder must be verified |
| CPU decode | Experimental | --software mode for diagnosis, more CPU use expected |

Record each tested tuple, not a broad family claim:

| Date | iPhone/iOS | Board / laptop / USB port | Cable | Windows / capture driver | GPU/driver | iostream/mpv revisions | Video + latency | Power | Status |
|---|---|---|---|---|---|---|---|---|---|
| — | — | — | — | — | — | — | Not measured | Not measured | Untested |

Status levels: Experimental (untested), Compatible (basic display observed),
Verified (documented benchmark and charge/thermal test), Unsupported (reproducible failure).
An unknown device is not rejected by name. UI and USB backend capability determine
what works; do not infer charging from USB version/connector.
