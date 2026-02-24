# gen_font.ps1 - Generate Vietnamese LVGL font files
# Requires: Node.js (https://nodejs.org) and internet connection
# Run from project root: .\tools\gen_font.ps1

Write-Host "=== Smart Wall Clock - Vietnamese Font Generator ===" -ForegroundColor Cyan

# ---- Check Node.js ----
if (-not (Get-Command node -ErrorAction SilentlyContinue)) {
    Write-Error "Node.js is not installed. Please install from https://nodejs.org and rerun."
    exit 1
}

# ---- Install lvgl-font-conv globally if needed ----
if (-not (Get-Command lvgl-font-conv -ErrorAction SilentlyContinue)) {
    Write-Host "Installing lvgl-font-conv..." -ForegroundColor Yellow
    npm install -g lv_font_conv
}

# ---- Directories ----
$FontsDir = "components\ui\fonts"
New-Item -ItemType Directory -Force -Path $FontsDir | Out-Null
New-Item -ItemType Directory -Force -Path "tools\ttf" | Out-Null

# ---- Download Roboto font if not present ----
$RobotoRegular = "tools\ttf\Roboto-Regular.ttf"
$RobotoBold = "tools\ttf\Roboto-Bold.ttf"

if (-not (Test-Path $RobotoRegular)) {
    Write-Host "Downloading Roboto-Regular.ttf..." -ForegroundColor Yellow
    Invoke-WebRequest -Uri "https://github.com/googlefonts/roboto/raw/main/src/hinted/Roboto-Regular.ttf" -OutFile $RobotoRegular
}
if (-not (Test-Path $RobotoBold)) {
    Write-Host "Downloading Roboto-Bold.ttf..." -ForegroundColor Yellow
    Invoke-WebRequest -Uri "https://github.com/googlefonts/roboto/raw/main/src/hinted/Roboto-Bold.ttf" -OutFile $RobotoBold
}

# ---- Vietnamese character ranges ----
# 0x0020-0x007E : Basic Latin (ASCII)
# 0x00C0-0x024F : Latin Extended A+B
# 0x1EA0-0x1EF9 : Latin Extended Additional (core Vietnamese diacritics)
$VietRange = "0x20-0x7E,0xC0-0x24F,0x1EA0-0x1EF9"

# ---- Function to generate font ----
function Gen-Font {
    param($FontFile, $Size, $Bold, $OutName)
    $OutPath = "$FontsDir\$OutName.c"
    Write-Host "Generating $OutName ($Size px)..." -ForegroundColor Green
    $args_str = "--font `"$FontFile`" --size $Size --format lvgl --bpp 4 --range $VietRange -o `"$OutPath`""
    $result = cmd /c "lv_font_conv $args_str 2>&1"
    if ($LASTEXITCODE -ne 0) {
        Write-Host "  [warn] lv_font_conv failed, trying node path..." -ForegroundColor Yellow
        $NodeModulesPath = "$env:APPDATA\npm\lv_font_conv"
        $result2 = cmd /c "`"$NodeModulesPath`" $args_str 2>&1"
        if ($LASTEXITCODE -ne 0) { Write-Error "Failed to generate $OutName: $result2"; return }
    }
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Failed to generate $OutName"
    }
    else {
        Write-Host "  -> $OutPath" -ForegroundColor Gray
    }
}

# ---- Generate required font sizes ----
Gen-Font $RobotoRegular  16 $false "font_roboto_16"
Gen-Font $RobotoRegular  28 $false "font_roboto_28"
Gen-Font $RobotoBold     48 $true  "font_roboto_bold_48"

Write-Host ""
Write-Host "=== Font generation complete! ===" -ForegroundColor Cyan
Write-Host "Now run: idf.py build" -ForegroundColor Yellow
