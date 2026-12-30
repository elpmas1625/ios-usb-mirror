# Windows 11 x64 実機試験の準備

[確認した上流ソース](../THIRD_PARTY.md#source-review-for-v010-alpha)に基づく候補手順。
実機でのドライバ構成・復旧は未確認。テスト用 PC で作業し、端末のバックアップと
Apple Devices での認識を先に確認する。

## USB 対応 CLI

上流の Windows CI と同じ MINGW64 系を使う。Go 1.23.4 以上の Windows amd64 版、
Git、MSYS2 MINGW64 で次のパッケージが必要。README の vcpkg 例は上流 CI が
明記する MSVC と MinGW のリンク互換性問題があるため避ける。

```bash
pacman -S --needed mingw-w64-x86_64-toolchain mingw-w64-x86_64-libusb mingw-w64-x86_64-pkg-config
git clone https://github.com/Basmoussent/iostream.git
cd iostream
git checkout --detach b981593b237ae657d1f9bc4a5826a7bcd86ec058
export PATH=/mingw64/bin:$PATH
export PKG_CONFIG_PATH=/mingw64/lib/pkgconfig
export CC=x86_64-w64-mingw32-gcc CGO_ENABLED=1
pkg-config --modversion libusb-1.0
go build -o bin/iostream.exe ./cmd/iostream
cp /mingw64/bin/libusb-1.0.dll bin/
go version -m bin/iostream.exe
```

ビルド情報の GOOS=windows、GOARCH=amd64、CGO_ENABLED=1 とリビジョンを記録。
上流 Actions の iostream-windows を使う場合も同じコミットと DLL を確認する。
make windows と make build は USB 無効。DLL はローカルの exe 横に置く。
起動できない場合は MINGW64 の objdump -p で exe と DLL の依存先を確認する。
非公式 DLL 配布サイトを使わない。

## 接続と復旧

1. USB データ対応ケーブルで 1 台だけ直結し、ロックを解除して信頼を確認。
   デバイスマネージャーを接続別に表示し、変更前の親子関係、対象インターフェイス、
   ドライバ提供元・版と戻し方を手元に記録。識別子や devices 出力は公開しない。
2. まず既存構成で README の --doctor と --devices を試す。devices は空でも
   成功し得る。1 台の行を目視確認する。stream は先頭の端末を自動選択し、
   QuickTime 構成を有効化して H.264 を標準出力に書く。音声出力は指定しない。
3. 上流は libusb 用に WinUSB を案内するが、手順には複合親も表示する指定や
   古い未実装の記述がある。Apple VID 05AC や名称だけでは対象を確定できない。
   **親・ハブ・端末全体・同期用インターフェイスは変更しない。**
   別途 USB 記述子と接続位置で QuickTime 用の子を一意に照合でき、
   復旧用ドライバも確保できた場合のみ、管理者が手動で
   [Zadig](https://zadig.akeo.ie/) の List All Devices で当該子だけを確認し
   WinUSB を選択する。親の除外は維持する。特定できなければ中止。
   setup-driver、GUI 自動修復、署名検証やセキュリティの無効化は禁止。
   WinUSB で構成切替が可能かは未確認。列挙成功だけでは判定できない。
4. devices、映像、Apple Devices の再認識を再確認。停止時は Ctrl+C で終了を待つ。
   残留時は他の端末を外したまま iostream.exe deactivate を試し、抜き差しする。
   復旧は対象の子のプロパティ → ドライバー → 元に戻す。不可なら
   ドライバーの更新 → コンピューターを参照 → 一覧から元の互換ドライバを選ぶ。
   元の候補がなければ Apple Devices の公式修復を行い、再接続・必要時再起動。
   無関係なドライバパッケージを削除しない。同期・バックアップ認識まで確認する。
5. 切断・映像停止時は自動再接続しない。上流の usbadapter.go では長さ読取失敗時に
   読取処理だけが終了し得る。画面が止まったら Ctrl+C、両子プロセスの終了確認、
   再接続、再列挙、新規起動の順に行う。bridgeStop の通知は届かない場合があり、
   強制終了の警告が出たら復旧を確認する。古いストリーム途中から再開しない。

## mpv の照合

[公式導入案内](https://mpv.io/installation/)から選んだビルドの出所と
`mpv --version`、`mpv --hwdec=help`、`mpv --vo=help`、
`mpv --show-profile=low-latency` を確認。端末出力には同梱の mpv.com が使える。
ランチャーには mpv.exe を指定する。gpu + d3d11 + d3d11va は直接デコードの要求。
vd の Using hardware decoding (d3d11va) 表示と継続動作を確認し、
表示が取れなければ実デコーダは未確認とする。GPU 負荷だけから推定しない。
--software も別試行で確認する。

ライブは入力の到着間隔に従う --untimed、キャッシュ無効、4 KiB 入力バッファ、
単一デコードスレッド、nostreams、video-latency-hacks を使用。プロファイルの
lavf +nobuffer はプローブ中のパケット保持を避けるため採用しない。
低遅延設定の有効性、初期表示、乱れ、古いビルドでのオプション対応は要実測。
