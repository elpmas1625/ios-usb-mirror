# ios-usb-mirror

**v0.1.0-alpha — Windows x64 CI build and synthetic tests passed; physical iPhone testing pending.**

Low-latency USB iPhone mirroring for Windows, designed to avoid a phone app,
re-encoding and large additional host buffers. Video-only alpha. No cloud relay.

## 設計目標

- USB-C（データ通信可能なケーブル）による有線接続。iPhone側アプリ・脱獄不要を目標。
- 受信済みH.264を再圧縮せず、Windows側でGPUデコードと表示を行う。
- データと給電の同時利用。充電電力や残量維持はPCポート・ケーブル・iPhoneの仕様に依存。
- 機種をハードコードしない。iPhone 15以降、Lightning/iPadも追加開発が小さい場合は検証対象。
- CPU・GPU・RAM・VRAMを実測し、READMEで一般的な動画再生と比較する。

## v0.1-alpha の構成

```text
iPhone (system capture / H.264) -- USB data + power -- Windows
  iostream.exe stream --> bounded OS byte pipe --> mpv.exe (D3D11VA / D3D11)
                         ios-usb-mirror.exe: process control + metrics
```

The launcher uses an OS pipe directly; it does not decode/copy frames itself.
The external USB backend implements the undocumented QuickTime capture mechanism.
mpv requests direct D3D11VA hardware decoding (actual decoder depends on driver
and stream); `--software` requests CPU decode for diagnostic comparison.
USB protocol and renderer internals are **not** custom implementations in v0.1.

## Download / 配布版

[GitHub Releases](https://github.com/elpmas1625/ios-usb-mirror/releases) lists the v0.1 alpha preview when published. The Windows x64 ZIP includes the launcher, documentation and helper scripts, with a SHA-256 checksum. iostream and mpv executables are separately required; no drivers are bundled or installed automatically. Physical iPhone operation is unverified.

## Build (Windows 11 x64)

Requirements: Visual Studio 2022 C++ workload, CMake 3.20+, Windows SDK.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The [first CI run](https://github.com/elpmas1625/ios-usb-mirror/actions/runs/52715009254) passed both Windows x64 and Linux portable unit jobs. The unsigned alpha launcher artifact is available in that run (dependencies not bundled). Windows CI is defined in `.github/workflows/ci.yml`; hosted tests use a mock
byte stream and cannot prove USB/iPhone or GPU compatibility. Linux only builds
the portable unit tests. No binaries are bundled here.

## Dependencies and driver preparation

Install **from official sources only** (user-provided executables; this app does
not install or change system drivers):

1. [iostream](https://github.com/Basmoussent/iostream), Windows build with USB/libusb
   support. Upstream documents `devices` and `stream`. Check its current build
   instructions and driver requirements; the pure-Go build without USB support
   is insufficient for real capture.
2. [mpv](https://mpv.io/installation/), Windows build supporting D3D11VA.
3. An unlocked iPhone with data-capable USB cable; normally trust the PC when
   asked on the phone. Connect only one iOS device during the alpha.

**Driver safety:** Windows Apple's existing device driver may conflict with the
USB driver required by the capture backend. Do not replace an entire Apple USB
device or disable Windows security settings. Review the upstream driver guide,
identify the exact device/interface, understand how to restore Apple Devices
sync/backup, and make the change yourself only if comfortable. If USB use fails,
restore the prior device-specific driver using Device Manager or the official
Apple Devices app. Do not install drivers from unofficial mirrors. If a session
is force-terminated, unplug/replug and follow upstream deactivate/recovery
instructions if necessary.

```powershell
$mirror = ".\build\Release\ios-usb-mirror.exe"
& $mirror --doctor --backend "C:\tools\iostream.exe" --player "C:\tools\mpv.exe"
& $mirror --devices --backend "C:\tools\iostream.exe"
& $mirror --backend "C:\tools\iostream.exe" --player "C:\tools\mpv.exe"
```

Close the player window or press Ctrl+C in the launcher. The launcher attempts
graceful capture shutdown and has a bounded termination fallback. No network
fallback or automatic changes to trust/driver/power settings. USB driver setup
and real device enumeration are hardware validation gates for v0.1.0.

## Performance / 負荷の目安

**未実測。表の「比較対象」は実測する基準であり、現在同等だと主張するものではありません。**

| 指標 | 比較対象・説明 | v0.1 現在 |
|---|---|---|
| CPU 全論理コア比 | 同一H.264のmpv/VLCハードウェア再生 | 未計測（目標5%以下、5600X級） |
| GPU 3D | 同条件mpvのウィンドウ描画 | 未計測 |
| GPU Video Decode | 同条件mpvのD3D11VAデコード | 未計測 |
| RAM（WS合計・private commit） | mpv単体の再生 + 軽量ランチャー | 未計測 |
| VRAM / shared GPU memory | mpvのデコード＋描画サーフェス | 未計測 |
| 総遅延（phone→display） | 高速度カメラで直接測定 | 目標 median 60ms以下、理想30ms以下 |
| iPhone発熱・給電 | 同条件の充電中非ミラーリング | 未計測 |

```powershell
& $mirror --benchmark --duration 300 --output benchmark-usb.json
& $mirror --replay .\reference.h264 --benchmark --duration 300 --output benchmark-replay.json
python scripts/compare_reports.py benchmark-replay.json benchmark-usb.json
```

上記はCPU・RAM・GPU関連カウンタの平均/P95/最大値・サンプル数をローカルJSONへ出力する。
測定できないGPU項目はnull。mpv再生時との相対負荷を表に出せる。
詳細は [ベンチマーク手順](docs/BENCHMARK.md)。高速度撮影と実機充電試験は別途必須。

## Compatibility / 対応範囲

[互換性表](docs/COMPATIBILITY.md)で機種・iOS・USBコントローラー・Windows・GPUを個別に検証する。
iPhone 15以降、Lightning、iPad、AMD/NVIDIA/IntelのGPUを候補にするが、物理検証済み機種はまだない。
給電とデータは別の評価軸。特定のマザーボードやUSB-PDを必須にはしない。

## Roadmap

- [x] Windows native launcher, direct pipe and independent decoder processes (source)
- [x] CPU/RAM/GPU counter report + comparison helper (source)
- [x] Portable core unit tests, Windows mock pipeline fixture and CI configuration
- [x] Passing Windows native CI with real compiler (mock tests only)
- [ ] Verify exact iostream and mpv revisions, driver setup and recovery on Windows 11
- [ ] Actual iPhone USB display, disconnect/reconnect and orientation
- [ ] Measure 30–60fps conditions, latency, resources and charging/heat
- [ ] Release v0.1.0 only after those gates; add integrated native decoder if beneficial

音声、録画、遠隔操作、HEVC対応、ドライバー自動インストールはv0.1-scope外。
初期版は1台の映像のみ。将来は性能が測定できた時点で内蔵デコーダと
フレーム計測を検討する。

[MIT](LICENSE) (original launcher source only). [Third-party notes](THIRD_PARTY.md).
