param([string]$Destination,[switch]$Loopback)
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path -Parent $PSScriptRoot
if (!$Destination) { $Destination = Join-Path $taskRoot 'outputs\SteamVRCapsIME-Setup' }
Push-Location $taskRoot
try {
    New-Item -ItemType Directory -Path work -Force | Out-Null
    & python -m unittest discover -s tests -p test_patch.py
    if ($LASTEXITCODE -ne 0) { throw 'Patch tests failed' }
    & node tests\adapter.test.js
    if ($LASTEXITCODE -ne 0) { throw 'JS adapter tests failed' }
    if ($Loopback) {
        & g++ -std=c++17 -Wall -Wextra -Werror -static tests\pad_test.cpp -o work\pad_test.exe -lws2_32 -lcrypt32
        if ($LASTEXITCODE -ne 0) { throw 'WebSocket test build failed' }
        & .\work\pad_test.exe
        if ($LASTEXITCODE -ne 0) { throw 'WebSocket tests failed' }
    }
    & node tests\jis.test.js
    if ($LASTEXITCODE -ne 0) { throw 'JIS layout tests failed' }
    & g++ -std=c++17 -Wall -Wextra -Werror -static tests\jis_test.cpp -o work\jis_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'JIS test build failed' }
    & .\work\jis_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'JIS tests failed' }
    & g++ -std=c++17 -Wall -Wextra -Werror -municode -static tests\bridge_test.cpp -o work\bridge_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'IPC test build failed' }
    & .\work\bridge_test.exe (Resolve-Path (Join-Path $Destination 'bin\win64\driver_capsime.dll')).Path
    if ($LASTEXITCODE -ne 0) { throw 'IPC tests failed' }
    & g++ -std=c++17 -Wall -Wextra -Werror -static tests\scans_test.cpp -o work\scans_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'Scan test build failed' }
    & .\work\scans_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'Scan tests failed' }
    & g++ -std=c++17 -Wall -Wextra -Werror tests\http_policy_test.cpp -o work\http_policy_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'HTTP policy test build failed' }
    & .\work\http_policy_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'HTTP policy tests failed' }
    & g++ -std=c++17 -Wall -Wextra -Werror -Wno-cast-function-type -municode -static tests\factory_test.cpp -o work\factory_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'Factory test build failed' }
    & .\work\factory_test.exe (Join-Path $Destination 'bin\win64\driver_capsime.dll')
    if ($LASTEXITCODE -ne 0) { throw 'Factory test failed' }
} finally { Pop-Location }
