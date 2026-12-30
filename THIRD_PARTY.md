# Third-party components

This repository contains original launcher/benchmark source. It does not contain,
download, link against, modify, or redistribute dependency binaries or Apple's
code. Users supply independent executables obtained from their official projects.

- [iostream](https://github.com/Basmoussent/iostream): capture backend; upstream
  README documents `devices` and `stream` (H.264 to stdout). Build with USB
  support; a pure-Go/no-USB build is not sufficient. Check the exact revision's
  LICENSE and its dependency notices before redistribution.
- [mpv](https://mpv.io/): independently installed video player with D3D11/D3D11VA
  support. mpv builds have their own applicable license and dependency obligations.
- [quicktime_video_hack](https://github.com/danielpaulus/quicktime_video_hack):
  upstream USB protocol research; no code from it is included here.
- [Mirract](https://github.com/RayrenSX/iPhoneMirror): GPL-3.0 project, architectural
  reference only; do not paste or copy its code into this MIT repository.

Driver installation is outside this program. Do not bundle drivers, executables,
or change licenses without review. The MIT license here covers only this
project's original source.

## Source review for v0.1.0-alpha

These pins identify inspected source, not binaries tested on a device.

- [iostream b981593b237ae657d1f9bc4a5826a7bcd86ec058](https://github.com/Basmoussent/iostream/tree/b981593b237ae657d1f9bc4a5826a7bcd86ec058)
  (MIT). See `.github/workflows`, `Makefile`, `internal/cli/{devices,stream}.go`,
  `internal/usb/backend_libusb.go` and `docs/WINDOWS.md`. Its go.mod replaces
  quicktime_video_hack with the [Basmoussent fork af6add014cc3](https://github.com/Basmoussent/quicktime_video_hack/tree/af6add014cc3/screencapture).
  Review that fork, gousb, libusb and all other dependencies separately before distribution.
- [mpv 58b912f0c0eeb94e29d81883a1859aa8f42feeaf](https://github.com/mpv-player/mpv/tree/58b912f0c0eeb94e29d81883a1859aa8f42feeaf)
  [options](https://github.com/mpv-player/mpv/blob/58b912f0c0eeb94e29d81883a1859aa8f42feeaf/DOCS/man/options.rst),
  [profiles](https://github.com/mpv-player/mpv/blob/58b912f0c0eeb94e29d81883a1859aa8f42feeaf/etc/builtin.conf),
  `DOCS/man/mpv.rst`, `stream/stream_file.c` and `video/decode/vd_lavc.c`.
  Build options and linked codecs affect licensing and capabilities.
