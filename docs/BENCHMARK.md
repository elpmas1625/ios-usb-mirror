# Benchmark protocol

## PC metrics

The launcher measurements include the launcher and the two direct child processes
(iostream + mpv), or launcher + mpv for replay. It polls once per second; playback startup
is included. It writes JSON on stop, with `completed=false` for partial runs.
Do not use incomplete runs in comparisons. The default test duration is 300 s.

- CPU = sum of process kernel and user CPU time divided by elapsed wall time and
  active logical processors, expressed as percent of the entire system.
- RAM working set = sum of resident working sets; shared pages may be counted
  more than once. Private commit is also reported and is not resident RAM.
- GPU: Windows PDH GPU Engine counters filtered by PID; the maximum across
  matching physical engines for VideoDecode and 3D is shown separately. If the
  counter or instance is not available, JSON uses null (not zero).
- GPU dedicated/shared memory = matching per-process GPU memory usage summed
  over adapter instances; shared allocations may be counted twice. Not total board use.
- Mean, nearest-rank P95, maximum and sample count are published independently.
  Hardware decode request is **not proof** that it was negotiated.
- Not measured by this alpha: actual received/displayed FPS, bitrate,
  dropped frames, queue age, decoder timing, iPhone load and glass-to-glass latency.
  These need instrumented upstream or external measurements.

Get system metadata (review before sharing):
```powershell
.\scripts\hardware.ps1 > hardware.json
```

### Same-content comparison

1. Set Windows power plan, display refresh, size, brightness, codec, resolution,
   fps and GPU driver. Use the same PC, charge level and a repeatable phone scene.
2. Run USB for 300 s three times after a repeatable warmup; record phone model/iOS,
   motherboard USB port/controller, data cable, driver and both executable revisions.
3. Use an approved local H.264 capture of the same scene for the mpv replay baseline
   (with identical resolution/fps, window size and decoder); replay loop runs paced.
   The baseline includes the same small launcher and mpv, without the USB sender.
4. Record CPU, GPU engines, RAM and GPU memory, and compare like-for-like:
```powershell
.\build\Release\ios-usb-mirror.exe --benchmark --duration 300 --output benchmark-usb.json
.\build\Release\ios-usb-mirror.exe --replay .\reference.h264 --benchmark --duration 300 --output benchmark-replay.json
python .\scripts\compare_reports.py benchmark-replay.json benchmark-usb.json
```
5. For VLC, Edge local video and OBS preview, use the same clip/viewport and
   hardware decode; collect each full process tree with Windows Performance Monitor
   or a trusted equivalent. Don't compare web streaming + network buffering or
   OBS encoding against local preview; disclose extra process/scene overhead.
6. Publish mean/P95/max, sample count, conditions, and median of three runs.
   No relative comparison when the denominator is zero or measurement is missing.

## Latency and iPhone load

- High-speed camera capturing both iPhone and Windows display at once. Show a
  changing timer or a repeated visual transition on the phone; report at least
  30 paired changes for median/P95. At 240fps the frame granularity is ~4.17ms.
  PC stage timestamps are not glass-to-glass delay.
- Test 30/60fps where actually emitted, 20-minute identical workloads with and
  without mirroring. Record surface temperature at a repeatable point, ambient
  temperature, phone battery %, brightness, case, and workload. Charging can
  itself raise temperature; use a matched charging baseline.
- Charge/USB: compare data+power with the same cable and port with USB data/power
  meter if available; confirm data rates and power negotiation are not degraded
  by the meter. Run 60 minutes under representative load and log battery change.
  Report both negotiated/measured power and net battery change where available.
  The app cannot force power delivery or guarantee net charging.

## Initial target gates (not measurements)

Under representative 1080p-class H.264 60fps, target median end-to-end <= 60ms
(stretch <=30ms), stable playback, total PC CPU <= 5% on a Ryzen 5 5600X-class
system and low RAM/VRAM overhead. Do not downgrade video resolution solely to
hit a number unless the user opts in. Measure before establishing an actual
RAM/VRAM or GPU target; no simulated numbers in README.

## 判定上の注意

- 測定開始は子の起動とカウンタ初期化の後。映像待ちも含む。completed は
  要求時間の経過とプロセス監視の結果で、連続表示の証明にはならない。
  停止画面、途中のソフトウェア切替、切断、強制停止があった回は除外する。
  JSON の生成前に起動自体が失敗した場合はファイルがないこともある。
- 1 秒ごとの有効値だけで集計し、無効な百分率や負値は除外する。全欠損は null。
  PDH は列挙できた PID・アダプターの範囲に限る。消えたインスタンスは検出できない。
  比較表の n は replay/USB の順。どちらかの件数が要求秒数に満たなければ
  その倍率は N/A。経過時間が要求より短い回、1 秒以上超過した回も比較しない。
- 同一 PC・同一 mpv 版で、許諾済みの同一映像を使う。生 H.264 は時刻情報が
  不十分な場合がある。実再生時間、fps、解像度、デコーダ、表示サイズを別途照合し、
  可能なら試験より長い素材でループ境界を避ける。確認できなければ倍率を掲載しない。
  USB は到着駆動、replay は時刻駆動でバッファ設定も異なるため、
  差分にはプレイヤー設定とファイル I/O の影響も含む。USB 単体のコストとは断定できない。
  README 掲載時は各回のばらつきと条件を併記する。再試行には新しい出力名を使う。
