param(
    [switch]$Silent,
    [switch]$SkipDSA
)

$ErrorActionPreference = "Stop"

function Write-Step([string]$msg) {
    Write-Host "[STEP] $msg" -ForegroundColor Cyan
}

function Write-Info([string]$msg) {
    Write-Host "[INFO] $msg" -ForegroundColor Gray
}

function Write-WarnMsg([string]$msg) {
    Write-Host "[WARN] $msg" -ForegroundColor Yellow
}

function Test-Administrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

if (-not (Test-Administrator)) {
    Write-WarnMsg "Please run this script as Administrator for driver installation."
}

$root = Split-Path -Parent $PSScriptRoot
$downloadDir = Join-Path $root "downloads"
New-Item -ItemType Directory -Force -Path $downloadDir | Out-Null

Write-Step "System summary"
Get-CimInstance Win32_Processor | Select-Object -First 1 Name, NumberOfCores, NumberOfLogicalProcessors | Format-List
Get-CimInstance Win32_ComputerSystem | Select-Object TotalPhysicalMemory | Format-List
Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion, DriverDate | Format-List

if (-not $SkipDSA) {
    Write-Step "Downloading Intel Driver & Support Assistant"
    $dsaUrls = @(
        "https://dsadata.intel.com/installer/Intel-Driver-and-Support-Assistant-Installer.exe",
        "https://downloadmirror.intel.com/28425/a08/Intel-Driver-and-Support-Assistant-Installer.exe"
    )
    $dsaExe = Join-Path $downloadDir "Intel-DSA-Installer.exe"
    $downloaded = $false
    foreach ($url in $dsaUrls) {
        try {
            Invoke-WebRequest -Uri $url -OutFile $dsaExe
            $downloaded = $true
            Write-Info "Downloaded from $url"
            break
        } catch {
            Write-WarnMsg "Download failed from $url"
        }
    }

    if (-not $downloaded) {
        Write-WarnMsg "Automatic download blocked by network policy. Opening Intel support pages in browser."
        Start-Process "https://www.intel.com/content/www/us/en/support/detect.html"
        Start-Process "https://www.intel.com/content/www/us/en/support/products/96551/graphics/processor-graphics/intel-uhd-graphics-family/intel-uhd-graphics-620.html"
        return
    }

    Write-Step "Launching Intel Driver & Support Assistant installer"
    if ($Silent) {
        try {
            Start-Process -FilePath $dsaExe -ArgumentList "/S" -Wait
            Write-Info "Silent install command sent."
        } catch {
            Write-WarnMsg "Silent install failed. Launching interactive installer."
            Start-Process -FilePath $dsaExe
        }
    } else {
        Start-Process -FilePath $dsaExe
    }

    Write-Info "After install, open Intel Driver & Support Assistant and install Intel Graphics driver updates."
}

Write-Step "Post-install check command"
Write-Host "Run this after reboot:" -ForegroundColor Green
Write-Host "  Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion,DriverDate" -ForegroundColor Green
Write-Host "Expected: Intel UHD graphics driver (not Microsoft Basic Display Adapter)." -ForegroundColor Green
