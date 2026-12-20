# Downloads the prebuilt Qt that the windows presets build against. It goes into the folder named by
# the QT_ROOT environment variable, for a Qt folder that several projects share, or else into .qt/
# at the repository root. Requires uv (https://docs.astral.sh/uv/).
#
# Keep the version the same here, in setup.sh and in CMakePresets.json.

$ErrorActionPreference = 'Stop'

$QtVersion = '5.15.2'
$QtArch = 'win64_msvc2019_64'
$QtArchDir = 'msvc2019_64'

$Root = Split-Path -Parent $PSScriptRoot
$QtRoot = if ($env:QT_ROOT) { $env:QT_ROOT } else { Join-Path $Root '.qt' }
$QtDir = Join-Path $QtRoot "$QtVersion\$QtArchDir"

if ((Test-Path (Join-Path $QtDir 'lib\cmake\Qt5Widgets')) -and
    (Test-Path (Join-Path $QtDir 'bin\windeployqt.exe'))) {
    Write-Host "Qt $QtVersion already installed at $QtDir"
    exit 0
}

if (-not (Get-Command uvx -ErrorAction SilentlyContinue)) {
    Write-Error 'uv is required. Install it from https://docs.astral.sh/uv/ and run this script again.'
}

# Beyond qtbase, these are what windeployqt stages into the installer: itself (qttools), the svg,
# webp, tga, tiff, wbmp and icns plugins, the translations, and the shader compiler ANGLE loads.
& uvx --from aqtinstall aqt install-qt windows desktop $QtVersion $QtArch -O $QtRoot `
    --archives qtbase qttools qtsvg qtimageformats qttranslations d3dcompiler_47
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Qt $QtVersion installed at $QtDir"
