<# 
MyOS Windows Build Script
Run in PowerShell as Administrator
#>

Write-Host "MyOS Windows Build Setup" -ForegroundColor Cyan

# Check if running as admin
if (-NOT ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole] "Administrator")) {
    Write-Error "Please run PowerShell as Administrator"
    exit 1
}

# Install Chocolatey if not present
if (-not (Get-Command choco -ErrorAction SilentlyContinue)) {
    Write-Host "Installing Chocolatey..." -ForegroundColor Yellow
    Set-ExecutionPolicy Bypass -Scope Process -Force
    [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072
    iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))
    refreshenv
}

# Install build dependencies
Write-Host "Installing build tools..." -ForegroundColor Yellow
choco install -y make nasm xorriso mtools python3 git

# Install cross-compiler via scoop (alternative)
if (-not (Get-Command x86_64-elf-gcc -ErrorAction SilentlyContinue)) {
    Write-Host "Installing x86_64-elf-gcc via scoop..." -ForegroundColor Yellow
    if (-not (Get-Command scoop -ErrorAction SilentlyContinue)) {
        iex (new-object net.webclient).downloadstring('https://get.scoop.sh')
    }
    scoop install gcc-x86-64-elf
}

# Verify installation
Write-Host "Verifying tools..." -ForegroundColor Green
$tools = @("make", "nasm", "xorriso", "x86_64-elf-gcc", "python")
foreach ($tool in $tools) {
    if (Get-Command $tool -ErrorAction SilentlyContinue) {
        Write-Host "  ✓ $tool" -ForegroundColor Green
    } else {
        Write-Host "  ✗ $tool (MISSING)" -ForegroundColor Red
    }
}

Write-Host "`nBuild environment ready!" -ForegroundColor Cyan
Write-Host "Run: make limine && make iso" -ForegroundColor Yellow