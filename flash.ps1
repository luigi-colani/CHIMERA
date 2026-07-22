# Flash the built firmware to the ESP32-C3. USER step only (touches the serial
# port). Default COM7 — pass -Port to override.
param([string]$Port = 'COM8')
$env:MSYSTEM = ''
$tools  = "$env:USERPROFILE\.espressif\tools"
$idf    = "$env:USERPROFILE\Desktop\espressif-ide\esp-idf-v5.5.4"
$python = "$env:USERPROFILE\.espressif\python_env\idf5.5_py3.12_env\Scripts\python.exe"
$env:IDF_PATH = $idf
$env:IDF_TOOLS_PATH = "$env:USERPROFILE\.espressif"
$env:IDF_PYTHON_ENV_PATH = "$env:USERPROFILE\.espressif\python_env\idf5.5_py3.12_env"
$env:PATH = "$tools\cmake\3.30.2\bin;$tools\ninja\1.12.1;$tools\riscv32-esp-elf\esp-14.2.0_20260121\riscv32-esp-elf\bin;$env:PATH"

Set-Location $PSScriptRoot
& "$python" "$idf\tools\idf.py" -p $Port flash 2>&1
exit $LASTEXITCODE
