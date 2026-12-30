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
