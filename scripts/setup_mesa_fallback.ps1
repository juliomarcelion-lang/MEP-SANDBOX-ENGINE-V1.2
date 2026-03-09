param(
    [switch]$Force
)

$ErrorActionPreference = "Stop"

function Find-MesaAsset($assets) {
    $candidates = @(
        ($assets | Where-Object { $_.name -match "release-msvc" -and $_.name -match "\.(zip|7z)$" }),
        ($assets | Where-Object { $_.name -match "release" -and $_.name -match "\.(zip|7z)$" }),
        ($assets | Where-Object { $_.name -match "\.(zip|7z)$" })
    )

    foreach ($set in $candidates) {
        if ($set -and $set.Count -gt 0) {
            return $set[0]
        }
    }

    return $null
}

$root = Split-Path -Parent $PSScriptRoot
$downloadDir = Join-Path $root "downloads"
$fallbackDir = Join-Path $root "runtime\mesa"
New-Item -ItemType Directory -Force -Path $downloadDir | Out-Null
New-Item -ItemType Directory -Force -Path $fallbackDir | Out-Null

Write-Host "[STEP] Querying latest Mesa Windows release..." -ForegroundColor Cyan
$release = Invoke-RestMethod -Uri "https://api.github.com/repos/pal1000/mesa-dist-win/releases/latest"
$asset = Find-MesaAsset $release.assets

if (-not $asset) {
    throw "Could not find a usable ZIP/7Z asset in latest mesa-dist-win release."
}

$zipPath = Join-Path $downloadDir $asset.name
if ((-not (Test-Path $zipPath)) -or $Force) {
    Write-Host "[STEP] Downloading $($asset.name)..." -ForegroundColor Cyan
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $zipPath
}

Write-Host "[STEP] Extracting fallback runtime..." -ForegroundColor Cyan
if (Test-Path $fallbackDir) {
    Get-ChildItem $fallbackDir -Force | Remove-Item -Recurse -Force
}

$ext = [System.IO.Path]::GetExtension($zipPath).ToLowerInvariant()
if ($ext -eq ".zip") {
    Expand-Archive -Path $zipPath -DestinationPath $fallbackDir -Force
} elseif ($ext -eq ".7z") {
    $tar = Get-Command tar -ErrorAction SilentlyContinue
    if ($tar) {
        & tar -xf $zipPath -C $fallbackDir
        if ($LASTEXITCODE -ne 0) {
            Write-Host "[WARN] tar could not extract .7z, trying portable 7zr..." -ForegroundColor Yellow
            $toolsDir = Join-Path $root "tools"
            New-Item -ItemType Directory -Force -Path $toolsDir | Out-Null
            $sevenZrExe = Join-Path $toolsDir "7zr.exe"
            if (-not (Test-Path $sevenZrExe)) {
                Invoke-WebRequest -Uri "https://www.7-zip.org/a/7zr.exe" -OutFile $sevenZrExe
            }
            & $sevenZrExe x $zipPath "-o$fallbackDir" -y | Out-Null
            if ($LASTEXITCODE -ne 0) {
                throw "7zr extraction failed."
            }
        }
    } else {
        $sevenZip = Get-Command 7z -ErrorAction SilentlyContinue
        if ($sevenZip) {
            & 7z x $zipPath "-o$fallbackDir" -y
        } else {
            $toolsDir = Join-Path $root "tools"
            New-Item -ItemType Directory -Force -Path $toolsDir | Out-Null
            $sevenZrExe = Join-Path $toolsDir "7zr.exe"
            if (-not (Test-Path $sevenZrExe)) {
                Invoke-WebRequest -Uri "https://www.7-zip.org/a/7zr.exe" -OutFile $sevenZrExe
            }
            & $sevenZrExe x $zipPath "-o$fallbackDir" -y | Out-Null
            if ($LASTEXITCODE -ne 0) {
                throw "No extractor found for 7z and 7zr extraction failed."
            }
        }
    }
} else {
    throw "Unsupported archive type: $ext"
}

# Try to locate opengl32.dll and GLES software libraries
$openglDll = Get-ChildItem $fallbackDir -Recurse -Filter opengl32.dll -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $openglDll) {
    Write-Host "[WARN] Could not find opengl32.dll in extracted package." -ForegroundColor Yellow
    Write-Host "You may need to extract a different Mesa package manually." -ForegroundColor Yellow
} else {
    Write-Host "[OK] Found fallback OpenGL DLL: $($openglDll.FullName)" -ForegroundColor Green
}

Write-Host "[DONE] Mesa fallback setup complete." -ForegroundColor Green
Write-Host "Use run_game_fallback.bat to launch with software OpenGL fallback." -ForegroundColor Green
