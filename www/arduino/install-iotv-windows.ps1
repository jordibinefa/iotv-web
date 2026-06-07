# install-iotv-windows.ps1
# Instal·lacio automatitzada IoT-Vertebrae per a Windows
# Jordi Binefa - Formacio Professional
#
# Us:
#   powershell -ExecutionPolicy Bypass -File .\install-iotv-windows.ps1

$ErrorActionPreference = "Stop"

Write-Host ""
Write-Host "=== IoT-Vertebrae - Instal·lador Windows ===" -ForegroundColor Cyan
Write-Host ""

# 1. Crear directori de dades curt
Write-Host "[1] Creant directori C:\Ar..." -ForegroundColor Yellow
New-Item -ItemType Directory -Path "C:\Ar" -Force | Out-Null
New-Item -ItemType Directory -Path "C:\Ar\staging" -Force | Out-Null
New-Item -ItemType Directory -Path "C:\Ar\user" -Force | Out-Null

# 2. Descarregar arduino-cli si no existeix
$CLI_DIR  = "$env:LOCALAPPDATA\arduino-cli"
$CLI_PATH = "$CLI_DIR\arduino-cli.exe"

if (Test-Path $CLI_PATH) {
    Write-Host "[2] arduino-cli ja instal·lat: $CLI_PATH" -ForegroundColor Green
} else {
    Write-Host "[2] Descarregant arduino-cli..." -ForegroundColor Yellow
    New-Item -ItemType Directory -Path $CLI_DIR -Force | Out-Null
    $ZIP = "$env:TEMP\arduino-cli.zip"
    Invoke-WebRequest -Uri "https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip" -OutFile $ZIP
    Expand-Archive $ZIP -DestinationPath $CLI_DIR -Force
    Remove-Item $ZIP
    Write-Host "   OK: $CLI_PATH" -ForegroundColor Green
}

# 3. Crear fitxer de configuracio
Write-Host "[3] Creant configuracio a C:\Ar\arduino-cli.yaml..." -ForegroundColor Yellow

$yaml  = "board_manager:" + "`n"
$yaml += "    additional_urls:" + "`n"
$yaml += "        - https://raw.githubusercontent.com/vishalsoniindia/Multi_ESP32_Package/refs/heads/main/package_multi_esp32_index.json" + "`n"
$yaml += "        - https://iotv.binefa.cat/arduino/iot-vertebrae/package_iotv_index.json" + "`n"
$yaml += "        - https://iotv.binefa.cat/arduino/iot-vertebrae-legacy/package_iotv_legacy_index.json" + "`n"
$yaml += "directories:" + "`n"
$yaml += "    data: C:\Ar" + "`n"
$yaml += "    downloads: C:\Ar\staging" + "`n"
$yaml += "    user: C:\Ar\user" + "`n"

[System.IO.File]::WriteAllText("C:\Ar\arduino-cli.yaml", $yaml, [System.Text.Encoding]::UTF8)
Write-Host "   OK" -ForegroundColor Green

# 4. Actualitzar index
Write-Host "[4] Actualitzant index de packages..." -ForegroundColor Yellow
& $CLI_PATH --config-file "C:\Ar\arduino-cli.yaml" core update-index

# 5. Instal·lar esp32_board_0 2.0.17
Write-Host "[5] Instal·lant esp32_board_0 2.0.17 (tools del legacy)..." -ForegroundColor Yellow
& $CLI_PATH --config-file "C:\Ar\arduino-cli.yaml" core install "esp32_board_0:esp32@2.0.17"

# 6. Instal·lar IoTVertebrae legacy
Write-Host "[6] Instal·lant IoTVertebrae-legacy (ESP32 WROOM-32D)..." -ForegroundColor Yellow
& $CLI_PATH --config-file "C:\Ar\arduino-cli.yaml" core install "IoTVertebrae-legacy:esp32"

# 7. Instal·lar IoTVertebrae S3
Write-Host "[7] Instal·lant IoTVertebrae (ESP32-S3)..." -ForegroundColor Yellow
& $CLI_PATH --config-file "C:\Ar\arduino-cli.yaml" core install "IoTVertebrae:esp32"

# 8. Verificar
Write-Host ""
Write-Host "=== Packages instal·lats ===" -ForegroundColor Cyan
& $CLI_PATH --config-file "C:\Ar\arduino-cli.yaml" core list

# 9. Afegir funcions al perfil PowerShell
Write-Host ""
Write-Host "[8] Afegint funcions al perfil PowerShell..." -ForegroundColor Yellow

$PROFILE_DIR = Split-Path $PROFILE
New-Item -ItemType Directory -Path $PROFILE_DIR -Force | Out-Null

$fn  = "" + "`n"
$fn += "# IoT-Vertebrae CLI (afegit per install-iotv-windows.ps1)" + "`n"
$fn += '$IOTV_CLI    = "' + $CLI_PATH + '"' + "`n"
$fn += '$IOTV_CFG    = "C:\Ar\arduino-cli.yaml"' + "`n"
$fn += '$IOTV_S3     = "IoTVertebrae:esp32:iot_vertebrae"' + "`n"
$fn += '$IOTV_LEGACY = "IoTVertebrae-legacy:esp32:iot_vertebrae_legacy"' + "`n"
$fn += 'function iotv-compile-s3     { param($sketch)        & $IOTV_CLI --config-file $IOTV_CFG compile --fqbn $IOTV_S3     $sketch }' + "`n"
$fn += 'function iotv-compile-legacy { param($sketch)        & $IOTV_CLI --config-file $IOTV_CFG compile --fqbn $IOTV_LEGACY $sketch }' + "`n"
$fn += 'function iotv-upload-s3      { param($sketch, $port) & $IOTV_CLI --config-file $IOTV_CFG upload  --fqbn $IOTV_S3     --port $port $sketch }' + "`n"
$fn += 'function iotv-upload-legacy  { param($sketch, $port) & $IOTV_CLI --config-file $IOTV_CFG upload  --fqbn $IOTV_LEGACY --port $port $sketch }' + "`n"

Add-Content -Path $PROFILE -Value $fn
Write-Host "   Funcions afegides a: $PROFILE" -ForegroundColor Green

# 10. Instruccions finals
Write-Host ""
Write-Host "=== Instal·lacio completada ===" -ForegroundColor Green
Write-Host ""
Write-Host "Per compilar (nova sessio PowerShell):" -ForegroundColor White
Write-Host "  iotv-compile-legacy C:\Users\cf\Documents\Arduino\BasicAnalog\BasicAnalog.ino" -ForegroundColor Gray
Write-Host "  iotv-compile-s3     C:\Users\cf\Documents\Arduino\BasicAnalog\BasicAnalog.ino" -ForegroundColor Gray
Write-Host ""
Write-Host "Per pujar:" -ForegroundColor White
Write-Host "  iotv-upload-legacy C:\...\sketch.ino COM3" -ForegroundColor Gray
Write-Host "  iotv-upload-s3     C:\...\sketch.ino COM3" -ForegroundColor Gray
