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

## USB-C 実機チェックリスト

- [ ] [準備・復旧](WINDOWS.md)に従い、OS ビルド、iOS、機種、ポート位置、
  USB コントローラー、ケーブル、GPU、各ドライバと実行ファイルの版を記録。
  上流 fork は QuickTime subclass を 0xFD に固定している。
  旧 0x2A の端末は検出できない可能性がある。機種名だけで判定しない。
- [ ] 通信と充電表示を両方確認。1 台の列挙、初回表示時間、縦横回転、
  動きの滑らかさ、実際のデコーダ、CPU フォールバックを確認。
- [ ] ウィンドウ終了、Ctrl+C、ケーブル切断を別々に試し、残留プロセスと
  USB 状態を確認。再接続後は新規起動で表示し、元の Apple Devices 認識も確認。
- [ ] [測定手順](BENCHMARK.md)に沿って同一映像の 300 秒比較を各 3 回、
  高速度撮影で 30 組以上の遅延、同一給電条件で各 20 分の温度差、
  60 分の電池残量差と可能なら実測電力を記録。異常発熱時は中止。
- [ ] ポート、ケーブル、PC を一条件ずつ変えて再試験。表には失敗と未確認も残す。
  UDID、シリアル、個人画面、ペアリング情報を共有しない。
