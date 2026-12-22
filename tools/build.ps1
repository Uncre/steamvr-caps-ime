param([string]$Compiler = 'g++', [string]$Destination,[switch]$Legacy)
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
if (!$Destination) { $Destination = Join-Path $taskRoot 'outputs\SteamVRCapsIME-Setup' }
$destination = $Destination
$bin = Join-Path $destination 'bin\win64'
New-Item -ItemType Directory -Path $bin -Force | Out-Null
$common = @('-std=c++17','-O2','-Wall','-Wextra','-Werror','-Wno-cast-function-type','-static','-static-libgcc','-static-libstdc++')
& $Compiler @common '-shared' (Join-Path $taskRoot 'src\driver.cpp') (Join-Path $taskRoot 'src\desktop_input.cpp') (Join-Path $taskRoot 'src\ui_patch.cpp') '-o' (Join-Path $bin 'driver_capsime.dll') '-luser32' '-ladvapi32' '-lws2_32' '-lcrypt32'
if ($LASTEXITCODE -ne 0) { throw 'DLL build failed' }
& $Compiler @common '-municode' (Join-Path $taskRoot 'src\host.cpp') '-o' (Join-Path $bin 'CapsImeHost.exe') '-luser32'
if ($LASTEXITCODE -ne 0) { throw 'Host build failed' }
& $Compiler @common '-municode' (Join-Path $taskRoot 'src\input_host.cpp') (Join-Path $taskRoot 'src\desktop_input.cpp') '-o' (Join-Path $bin 'CapsImeInput.exe') '-luser32'
if ($LASTEXITCODE -ne 0) { throw 'Input build failed' }
Copy-Item -LiteralPath (Join-Path $taskRoot 'driver\driver.vrdrivermanifest') -Destination $destination
foreach ($file in @('Install.bat','Uninstall.bat','Install.ps1','Uninstall.ps1','ReloadSteamUi.ps1','SetupCommon.ps1')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $destination
}
# Keep crash recovery identical to the dashboard code baked into the driver.
$header = [IO.File]::ReadAllText((Join-Path $taskRoot 'src\dashboard.h'))
$handle = [regex]::Match($header,'layout_handle\[\]=R"JS\((.+)\)JS";').Groups[1].Value
if (!$handle -or $handle.Contains("'")) { throw 'Invalid dashboard recovery text' }
$setup = Join-Path $destination 'SetupCommon.ps1'
[IO.File]::WriteAllText($setup,[IO.File]::ReadAllText($setup).Replace('__CAPS_IME_HANDLE__',$handle),[Text.UTF8Encoding]::new($false))
Copy-Item -LiteralPath (Join-Path $taskRoot 'README.md'),(Join-Path $taskRoot 'LICENSE') -Destination $destination
Copy-Item -LiteralPath (Join-Path $taskRoot 'third_party\openvr\LICENSE') -Destination (Join-Path $destination 'OpenVR-LICENSE.txt')
Copy-Item -LiteralPath (Join-Path $taskRoot 'adapter\caps-adapter.js') -Destination $destination
$adapter = [IO.File]::ReadAllText((Join-Path $destination 'caps-adapter.js'))
# Bind the ES module keyboard's local names to the original adapter contract.
$moduleAdapter = @'
/* SteamVR Caps IME module */
{
    const Rt = {qL: {VRKeyboardStatus: this.props.capsImeStatus || {}}};
    const V = Z, Se = Cn, ve = vn;
    const c = e.strShifted, a = e.strEmojiIndex, s = e.strKeyHandler, f = e.strDeadKeyNext;
'@
[IO.File]::WriteAllText((Join-Path $destination 'caps-module.js'), $moduleAdapter + "`n" + $adapter + "`n}", [Text.UTF8Encoding]::new($false))
if (!$Legacy) { Copy-Item -LiteralPath (Join-Path $taskRoot 'adapter\jis.js') -Destination (Join-Path $destination 'caps-module.js') }
Write-Output "Built $destination"
