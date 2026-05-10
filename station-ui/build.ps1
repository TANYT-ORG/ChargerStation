# =========================
# Station-UI Build Script (Clang-CL)
# =========================

$ErrorActionPreference = "Stop"

function Has-Command($name) {
    return (Get-Command $name -ErrorAction SilentlyContinue) -ne $null
}

function Ensure-Winget {
    if (-not (Has-Command winget)) {
        Write-Error "winget not found. Please update Windows or install App Installer."
    }
}

function Ensure-VisualStudio {
    Write-Host "Checking for Visual Studio Build Tools..."

    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vs = & $vswhere -latest -products * `
            -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
            -requires Microsoft.VisualStudio.Component.VC.Llvm.Clang `
            -requires Microsoft.VisualStudio.Component.VC.Llvm.ClangToolset `
            -property installationPath

        if ($vs) {
            Write-Host "Visual Studio Build Tools found."
            return
        }
    }

    Write-Host "Installing Visual Studio Build Tools with LLVM/Clang..."

    winget install --id Microsoft.VisualStudio.2022.BuildTools `
        --source winget `
        --accept-package-agreements `
        --accept-source-agreements `
        --silent `
        --override "--add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.Llvm.Clang --add Microsoft.VisualStudio.Component.VC.Llvm.ClangToolset --includeRecommended --passive"
}

function Ensure-CMake {
    Write-Host "Checking for CMake..."
    if (-not (Has-Command cmake)) {
        Write-Host "Installing CMake..."
        winget install --id Kitware.CMake `
            --accept-package-agreements `
            --accept-source-agreements `
            --source winget
    }
}

function Ensure-Git {
    Write-Host "Checking for Git..."
    if (-not (Has-Command git)) {
        Write-Host "Installing Git..."
        winget install --id Git.Git `
            --accept-package-agreements `
            --accept-source-agreements `
            --source winget
    }
}

function Update-Submodules {
    Write-Host "Updating git submodules..."
    git submodule update --init --recursive
}

function Build {
    $arch = if ([Environment]::Is64BitOperatingSystem) { "x64" } else { "Win32" }
    $buildDir = "build-win-$arch-clang"

    Write-Host "Building for Windows $arch using ClangCL"
    Write-Host "Build directory: $buildDir"

    $env:CMAKE_TLS_VERIFY = "1"
    $env:CMAKE_DOWNLOAD_NO_PROGRESS = "1"
    $env:CMAKE_HTTP_VERSION = "1.1"

    cmake -S . -B $buildDir `
        -G "Visual Studio 17 2022" `
        -A $arch `
        -T ClangCL `
        -DCMAKE_BUILD_TYPE=Release

    cmake --build $buildDir --config Release
}

# =========================
# Main
# =========================

Ensure-Winget
Ensure-Git
Ensure-CMake
Ensure-VisualStudio
Update-Submodules
Build

Write-Host "`nBuild completed successfully with ClangCL."