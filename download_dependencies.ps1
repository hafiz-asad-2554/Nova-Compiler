# download_dependencies.ps1
# Download and install portable CMake and LLVM-MinGW (no-admin required)

$ErrorActionPreference = "Stop"

# Paths
$tempDir = "$env:TEMP\novacpp-tools"
if (!(Test-Path $tempDir)) {
    New-Item -ItemType Directory -Path $tempDir | Out-Null
}

$cmakeZip = "$tempDir\cmake.zip"
$llvmZip = "$tempDir\llvm-mingw.zip"

$cmakeDest = "E:\cmake"
$llvmDest = "E:\llvm-mingw"

# 1. Download & Extract CMake if not exists
if (!(Test-Path "$cmakeDest\bin\cmake.exe")) {
    Write-Host "Downloading portable CMake..."
    $cmakeUrl = "https://github.com/Kitware/CMake/releases/download/v3.29.3/cmake-3.29.3-windows-x86_64.zip"
    Start-BitsTransfer -Source $cmakeUrl -Destination $cmakeZip
    
    Write-Host "Extracting CMake..."
    Expand-Archive -Path $cmakeZip -DestinationPath "E:\"
    
    # Rename extracted folder to E:\cmake
    if (Test-Path "E:\cmake-3.29.3-windows-x86_64") {
        Rename-Item -Path "E:\cmake-3.29.3-windows-x86_64" -NewName "cmake"
    }
    Remove-Item $cmakeZip -Force
    Write-Host "CMake installed successfully at E:\cmake!"
} else {
    Write-Host "CMake already exists at E:\cmake."
}

# 2. Download & Extract LLVM-MinGW if not exists
if (!(Test-Path "$llvmDest\bin\clang++.exe")) {
    Write-Host "Downloading LLVM-MinGW toolchain..."
    $llvmUrl = "https://github.com/mstorsjo/llvm-mingw/releases/download/20231128/llvm-mingw-20231128-ucrt-x86_64.zip"
    Start-BitsTransfer -Source $llvmUrl -Destination $llvmZip
    
    Write-Host "Extracting LLVM-MinGW..."
    Expand-Archive -Path $llvmZip -DestinationPath "E:\"
    
    # Rename extracted folder to E:\llvm-mingw
    if (Test-Path "E:\llvm-mingw-20231128-ucrt-x86_64") {
        Rename-Item -Path "E:\llvm-mingw-20231128-ucrt-x86_64" -NewName "llvm-mingw"
    }
    Remove-Item $llvmZip -Force
    Write-Host "LLVM-MinGW installed successfully at E:\llvm-mingw!"
} else {
    Write-Host "LLVM-MinGW already exists at E:\llvm-mingw."
}

Write-Host "All tools installed successfully!"
