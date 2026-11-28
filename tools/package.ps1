param([Parameter(Mandatory)][string]$Binary)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$dist = Join-Path $root 'dist'
$releases = Join-Path $dist 'releases'
$version = (Get-Content -LiteralPath "$root/src/VERSION" -Raw).Trim()
New-Item -ItemType Directory -Force -Path $releases, "$dist/docs" | Out-Null
Copy-Item -LiteralPath $Binary -Destination "$dist/retris.exe"
Copy-Item -LiteralPath "$root/src/shader.glsl", "$root/src/retris.ttf", "$root/README.md" -Destination $dist
Copy-Item -LiteralPath "$root/docs/CHANGELOG.md", "$root/docs/THIRD_PARTY.md" -Destination "$dist/docs"
$archive = Join-Path $releases "Retris-$version-windows-x64.zip"
$contents = @("$dist/retris.exe", "$dist/retris.ttf", "$dist/shader.glsl", "$dist/README.md", "$dist/docs")
Compress-Archive -LiteralPath $contents -DestinationPath $archive -Force
Get-ChildItem -LiteralPath $releases -Filter 'Retris-*-windows-x64.zip' |
    Where-Object FullName -ne $archive | Remove-Item
Write-Host "Ready $archive"
