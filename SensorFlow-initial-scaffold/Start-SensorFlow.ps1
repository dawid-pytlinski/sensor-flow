$ErrorActionPreference = "Stop"

Set-Location $PSScriptRoot

$root = $PSScriptRoot
$python = Join-Path $root ".venv_pasr_gpu\Scripts\python.exe"
$desktop = Join-Path $root "build-msvc\bin\sensorflow_desktop.exe"
$ssh = (Get-Command ssh.exe).Source

$configPath = Join-Path $root "SensorFlow.local.json"

if (-not (Test-Path -LiteralPath $configPath -PathType Leaf)) {
    throw "Create SensorFlow.local.json from SensorFlow.config.example.json."
}

$config = Get-Content `
    -LiteralPath $configPath `
    -Raw `
    -Encoding UTF8 | ConvertFrom-Json

$sshHost = [string]$config.ssh_host
$sshUser = [string]$config.ssh_user
$sshAlias = [string]$config.ssh_host_key_alias
$remotePath = [string]$config.remote_project_path
$qtBin = [string]$config.qt_bin

if ($sshHost -notmatch '^[A-Za-z0-9][A-Za-z0-9.-]*$') {
    throw "Invalid SSH host."
}

if ($sshUser -notmatch '^[A-Za-z_][A-Za-z0-9_.-]*$') {
    throw "Invalid SSH user."
}

if ($sshAlias -notmatch '^[A-Za-z0-9][A-Za-z0-9.-]*$') {
    throw "Invalid SSH host key alias."
}

if ($remotePath -notmatch '^/[A-Za-z0-9_./-]+$') {
    throw "Invalid remote project path."
}

if (-not (Test-Path -LiteralPath $qtBin -PathType Container)) {
    throw "Qt bin directory not found."
}

foreach ($path in @($python, $desktop)) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Required executable not found: $path"
    }
}



$gpu = $null
$tunnel = $null

function Test-VoiceServer {

    $client = [System.Net.Sockets.TcpClient]::new()

    try {

        $client.Connect("127.0.0.1", 8765)

        $stream = $client.GetStream()
        $stream.ReadTimeout = 1000

        $reader = [System.IO.StreamReader]::new($stream)
        $line = $reader.ReadLine()

        if (-not $line) {
            return $false
        }

        $response = $line | ConvertFrom-Json

        return (
            $response.type -eq "status" -and
            $response.state -eq "idle" -and
            $response.protocol -eq 1
        )

    } catch {
        return $false
    } finally {
        $client.Dispose()
    }
}

try {

    Write-Host "=== SENSORFLOW VOICE LAUNCHER ==="

    $busy = @(
        Get-NetTCPConnection `
            -LocalPort 8765,8766 `
            -State Listen `
            -ErrorAction SilentlyContinue
    )

    if ($busy.Count -gt 0) {
        throw "SensorFlow ports already occupied."
    }

    Write-Host "[1/3] Starting GPU server..."

    $gpu = Start-Process `
        -FilePath $python `
        -ArgumentList "-X utf8 -u gpu_asr/server.py" `
        -WorkingDirectory $root `
        -PassThru

    $ready = $false

    for ($i = 0; $i -lt 45; $i++) {

        if ($gpu.HasExited) {
            throw "GPU server exited."
        }

        try {

            $health = Invoke-RestMethod `
                -Uri "http://127.0.0.1:8766/health" `
                -TimeoutSec 2

            if (
                $health.status -eq "ready" -and
                $health.device -eq "cuda"
            ) {
                $ready = $true
                break
            }

        } catch {}

        Start-Sleep -Seconds 1
    }

    if (-not $ready) {
        throw "GPU server startup timeout."
    }

    Write-Host "GPU Server: READY"

    Write-Host "[2/3] Connecting to Raspberry Pi..."

    $remote = "cd $remotePath || exit 1; if ! lsusb -d 2886:0019 || ! grep -q Lite /proc/asound/cards; then echo ReSpeaker_NOT_AVAILABLE; sleep 8; exit 1; fi; exec env SENSORFLOW_ASR_BACKEND=gpu OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=3 .venv/bin/python -u -m sensorflow_voice.runtime.voice_server"

    $sshArgs = @(
        "-t",
        "-o", "ExitOnForwardFailure=yes",
        "-o", "HostKeyAlias=$sshAlias",
        "-o", "StrictHostKeyChecking=yes",
        "-o", "ServerAliveInterval=15",
        "-o", "ServerAliveCountMax=3",
        "-L", "127.0.0.1:8765:127.0.0.1:8765",
        "-R", "127.0.0.1:8766:127.0.0.1:8766",
        "${sshUser}@${sshHost}",
        ('"{0}"' -f $remote)
    )

    $tunnel = Start-Process `
        -FilePath $ssh `
        -ArgumentList $sshArgs `
        -WorkingDirectory $root `
        -PassThru

    Write-Host "Enter SSH password in the SSH window."

    $ready = $false

    for ($i = 0; $i -lt 300; $i++) {

        if ($tunnel.HasExited) {
            throw "SSH or ReSpeaker startup failed."
        }

        if (Test-VoiceServer) {
            $ready = $true
            break
        }

        Start-Sleep -Seconds 1
    }

    if (-not $ready) {
        throw "Voice server startup timeout."
    }

    Write-Host "Voice Server: READY"

    Write-Host "[3/3] Starting SensorFlow Desktop..."

    $env:PATH = "${qtBin};$env:PATH"

    $gui = Start-Process `
        -FilePath $desktop `
        -WorkingDirectory $root `
        -PassThru

    Write-Host "=== SENSORFLOW READY ==="

    $gui.WaitForExit()

    Start-Sleep -Seconds 2

} finally {

    foreach ($process in @($tunnel, $gpu)) {

        if ($null -ne $process -and -not $process.HasExited) {

            Stop-Process `
                -InputObject $process `
                -ErrorAction SilentlyContinue
        }
    }

    Write-Host "SensorFlow services stopped."
}
