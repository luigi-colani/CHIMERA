<#
  monitor.ps1 — serial monitor for CHIMERA (ESP32-C3).

  Interactive:   .\monitor.ps1                 (IDF monitor + backtrace decode; Ctrl+] exits)
  Capture:       .\monitor.ps1 -Capture        (append timestamped lines to a log; Ctrl+C stops)

  Params: -Port (default COM7), -Capture, -LogFile, -Baud (default 115200)
#>
param(
    [string]$Port = 'COM8',
    [switch]$Capture,
    [string]$LogFile = "$PSScriptRoot\monitor_capture.log",
    [int]$Baud = 115200
)
$ErrorActionPreference = 'Stop'
$projdir = $PSScriptRoot

if ($Capture) {
    Write-Host "Capturing $Port @ $Baud -> $LogFile  (Ctrl+C to stop)"
    $sp = New-Object System.IO.Ports.SerialPort $Port, $Baud, 'None', 8, 'One'
    $sp.ReadTimeout = 1000
    $sp.DtrEnable = $true
    $sp.RtsEnable = $true
    $sp.Open()
    try {
        while ($true) {
            try {
                $line = $sp.ReadLine()
                $out = "[$((Get-Date).ToString('HH:mm:ss.fff'))] $line"
                Write-Host $out
                Add-Content -Path $LogFile -Value $out -Encoding utf8
            } catch [System.TimeoutException] { }
        }
    } finally { $sp.Close(); Write-Host "`nCapture stopped. Log: $LogFile" }
    return
}

$env:MSYSTEM = ''
$tools  = "$env:USERPROFILE\.espressif\tools"
$idf    = "$env:USERPROFILE\Desktop\espressif-ide\esp-idf-v5.5.4"
$python = "$env:USERPROFILE\.espressif\python_env\idf5.5_py3.12_env\Scripts\python.exe"
$env:IDF_PATH            = $idf
$env:IDF_TOOLS_PATH      = "$env:USERPROFILE\.espressif"
$env:IDF_PYTHON_ENV_PATH = "$env:USERPROFILE\.espressif\python_env\idf5.5_py3.12_env"
$env:PATH = "$tools\cmake\3.30.2\bin;$tools\ninja\1.12.1;$tools\riscv32-esp-elf\esp-14.2.0_20260121\riscv32-esp-elf\bin;$env:PATH"

Write-Host "Opening IDF monitor on $Port  (Ctrl+] to exit)"
& "$python" "$idf\tools\idf.py" -C "$projdir" -p $Port monitor
