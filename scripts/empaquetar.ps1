# Genera la versión portable: dist\WCatalog (carpeta) y dist\WCatalog-<version>.zip.
# Uso: powershell -ExecutionPolicy Bypass -File scripts\empaquetar.ps1 [-Etiqueta beta1]
param([string]$Etiqueta = '')
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)

cmake --build build
if ($LASTEXITCODE -ne 0) { throw 'La compilación falló' }

$dest = 'dist\WCatalog'
if (Test-Path $dest) { Remove-Item $dest -Recurse -Force }   # sin restos de versiones anteriores
cmake --install build --prefix $dest
if ($LASTEXITCODE -ne 0) { throw 'La instalación falló' }

# el programa no arranca sin estas carpetas junto al .exe
foreach ($p in 'WCatalog.exe', 'web\index.html', 'templates\formatos.json', 'fonts\fuentes.json') {
    if (-not (Test-Path (Join-Path $dest $p))) { throw "Falta $p en el paquete" }
}

$version = (Select-String -Path CMakeLists.txt -Pattern 'VERSION ([0-9.]+) LANGUAGES').Matches[0].Groups[1].Value
if ($Etiqueta) { $version = "$version-$Etiqueta" }
$zip = "dist\WCatalog-$version.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path $dest -DestinationPath $zip
Write-Host "Listo: $dest y $zip"
