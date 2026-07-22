# Compile-only build for ESP32-C3. Used by CI / automated implementers so the
# serial port is never touched. Mirrors flash.ps1's toolchain env, minus the flash.
$env:MSYSTEM = ''
$tools  = "$env:USERPROFILE\.espressif\tools"
$idf    = "$env:USERPROFILE\Desktop\espressif-ide\esp-idf-v5.5.4"
$python = "$env:USERPROFILE\.espressif\python_env\idf5.5_py3.12_env\Scripts\python.exe"
$riscv    = "$tools\riscv32-esp-elf\esp-14.2.0_20260121\riscv32-esp-elf\bin"
$ninjadir = "$tools\ninja\1.12.1"
$cmake    = "$tools\cmake\3.30.2\bin"
$ccache   = "$tools\ccache\4.12.1\ccache-4.12.1-windows-x86_64"

$env:IDF_PATH = $idf
$env:IDF_TOOLS_PATH = "$env:USERPROFILE\.espressif"
$env:IDF_PYTHON_ENV_PATH = "$env:USERPROFILE\.espressif\python_env\idf5.5_py3.12_env"
$env:PATH = "$cmake;$ninjadir;$riscv;$ccache;$env:PATH"

Set-Location $PSScriptRoot
& "$python" "$idf\tools\idf.py" build 2>&1
exit $LASTEXITCODE
