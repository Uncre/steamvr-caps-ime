# SteamVR Caps IME

SteamVRの仮想キーボードを、日本語入力に使いやすいJIS配列に拡張するWindows x64用アドオンです。F1〜F12、独立した矢印キー、修飾キー、折りたたみ式テンキーをVR内で使えます。

[最新版をダウンロード](https://github.com/Uncre/steamvr-caps-ime/releases/latest) · [インストールと更新](#インストールと更新) · [使い方](#使い方)

**v0.1.xから更新する方へ**　v0.2.0以降のJIS配列では、IMEの「あ」と「A」を左上の**半角／全角**で切り替えます。Capsは大文字ロックです。

## なぜ作ったか

SteamVR標準のデスクトップ用キーボードは英語入力向けです。私の環境では、Microsoft IMEを「あ」にしても半角英数字が入力され、日本語を打てませんでした。日本語入力と半角英数入力の切り替えには、タスクバーの「あ」または「A」をクリックする必要がありました。

物理キーボードと同じ感覚で日本語を入力できるように、このアドオンを作りました。

## 動作条件

- Windows x64、SteamVR、Microsoft IME（日本語）が必要です。
- 旧形式の `virtualkeyboard.js` を使うSteamでは従来の配列が適用され、CapsでIMEを切り替えます。
- 入力先で日本語の入力言語を選んでください。IMEの半角／全角キーに別の機能を割り当てている場合は、その設定に従います。
- 管理者権限で起動したアプリでは、Windowsの制限によりキー入力が届かない場合があります。

## インストールと更新

1. SteamとSteamVRを終了します。SteamVRをまだ起動したことがない場合は、一度起動してから終了します。
2. [GitHub Releases](https://github.com/Uncre/steamvr-caps-ime/releases/latest) の「Assets」から `SteamVRCapsIME-v0.2.1-win64.zip` をダウンロードし、展開します。
3. 展開先の `Install.bat` をダブルクリックします。
4. SteamとSteamVRを起動します。

インストール先は `%LOCALAPPDATA%\SteamVRCapsIME\capsime` です。インストール後は展開フォルダを削除できます。更新も同じ手順です。

## 使い方

### 日本語を入力する

1. SteamVRダッシュボードの「デスクトップ」で入力欄を選び、キーボードを開きます。
2. 半角／全角でMicrosoft IMEを「あ」にして、ローマ字で入力します。
3. Spaceで変換し、矢印キーで候補を選びます。予測候補を選ぶときはTabを使います。Enterで確定します。

上下左右の矢印はShiftなしで押せます。Windowsが英語配列でも、通常入力はJISの刻印に合わせます。Ctrl・Alt・Winを使うショートカットはキーの位置を優先します。

### キーの表示

英字は通常、小文字で表示します。CapsかShiftのどちらかが有効なときは大文字で表示します。両方が有効なときは小文字に戻ります。

数字や記号が2つ並ぶキーでは、入力される文字を上に大きく、もう一方を下に小さく薄いグレーで表示します。例えば「1」のキーは、Shiftを押すと「!」が大きくなります。

### 修飾キーとショートカット

| 操作 | 動作 |
| --- | --- |
| Ctrl・Alt・Shiftを1回押す | 水色になり、次のキー入力やクリック、ドラッグが終わるまで有効。スクロールは最後の操作から0.5秒後に解除 |
| Ctrl・Alt・Shiftを0.4秒以内に2回押す | オレンジ色の鍵マークが付き、押した状態を維持 |
| Winを短く押す | スタートメニューを開く |
| Ctrl・Alt・Shift・Winを0.5秒長押しする | 押したキーをロック |
| ロック中のキーを1回押す | そのキーだけ解除 |

修飾キーは個別に組み合わせられます。例えば、CtrlをロックしてShiftを1回押し、S、Cと続けると、Ctrl＋Shift＋S、Ctrl＋Cの順に入力されます。

### テンキーと絵文字

- 右端の▶でテンキーを開き、◀で閉じます。本体のキーは動かず、移動バーが表示中のキーボードの中央に移ります。
- NumでNumLockを切り替えます。
- ☺でSteam標準の絵文字画面を開き、ABCで戻ります。

### 入力先とロック状態

デスクトップではWindowsに直接キー操作を送ります。Steamメニュー、OVR Advanced Settings、おやすみVRでも同じ配列を表示し、文字はSteamを通じて表示中のアプリに送ります。

修飾キーとNumLockはWindowsと状態を共有します。画面を切り替えてもロックは維持されます。キーボードを閉じると、アドオンが押していた修飾キーをすべて離します。NumLockの状態は変わりません。

## 更新後も古いキーボードが表示される場合

SteamVRを起動したままWindows PowerShellで次を実行し、キーボードを開き直してください。Steamの画面が一時的に閉じるため、入力途中の内容は先に保存してください。

```powershell
& "$env:LOCALAPPDATA\SteamVRCapsIME\capsime\ReloadSteamUi.ps1"
```

## アンインストール

SteamVRを終了し、エクスプローラーで `%LOCALAPPDATA%\SteamVRCapsIME\capsime` を開いて `Uninstall.bat` をダブルクリックします。

診断ログとバックアップはインストール先に残ります。

## 仕組み

OpenVRドライバーはSteamVRの起動時にSteamの `steamui` フォルダからキーボードのJavaScriptファイルを探し、入力処理を追加します。対応するSteamVRではダッシュボードのJavaScriptも1ファイル変更し、キーボードの幅を30%、高さを15%広げて移動バーを下げます。変更前にバックアップを取り、正常終了時に元に戻します。

ドライバーは `127.0.0.1:27391` でキーボードの操作を受け取り、テンキーの開閉状態をダッシュボードに通知します。補助プロセス `CapsImeInput.exe` が入力先にWindowsのキー操作を送ると、Microsoft IMEがローマ字入力や変換を処理します。

補助プロセスはキーボードの使用時に起動し、SteamVRとの通信が切れると保持中の修飾キーを離して終了します。Windows起動時の常駐登録は行いません。

Steamの更新でキーボードの実装が変わると、動作しなくなる場合があります。診断ログはインストール先の `bin/win64/caps-ime.log` にあります。

## ソースからビルド

ビルドにはMinGW-w64の `g++` が必要です。テストにはPython 3とNode.jsも使います。

```powershell
.\tools\build.ps1
.\tools\test.ps1
```

従来のCaps切り替え版は `.\tools\build.ps1 -Legacy` でビルドできます。

配布用ファイルは `outputs/SteamVRCapsIME-Setup` に生成されます。

## ライセンス

プロジェクト本体はMITライセンスです。OpenVR SDKにはValveのBSD 3-Clauseライセンスが適用されます。配布ZIPには `LICENSE` と `OpenVR-LICENSE.txt` を同梱しています。

## 注記

このプロジェクトはCodexを利用して作成しています。
