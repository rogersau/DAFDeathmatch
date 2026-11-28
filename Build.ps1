param(
    [string] $ToolsDirectory = "${env:ProgramFiles(x86)}\Steam\steamapps\common\DayZ Tools",
    [string] $SigningKey
)
$ErrorActionPreference = "Stop"
$builder = Join-Path $ToolsDirectory "Bin/AddonBuilder/AddonBuilder.exe"
$dest = Join-Path $PSScriptRoot "dist/@DAFDeathmatch/Addons"
New-Item -ItemType Directory -Path $dest -Force | Out-Null
# Build in a new directory so stale signatures or a failed pack cannot enter a release.
$temp = New-Item -ItemType Directory -Path (Join-Path $PSScriptRoot ("build/pack-" + [guid]::NewGuid()))
& $builder (Join-Path $PSScriptRoot "DAFDeathmatch") $temp.FullName -packonly -clear "-project=$PSScriptRoot" "-toolsDirectory=$ToolsDirectory"
if ($LASTEXITCODE -ne 0) { throw "Addon Builder failed ($LASTEXITCODE)" }
$pbo = Join-Path $temp.FullName "DAFDeathmatch.pbo"
if ($SigningKey) {
    $pub = [IO.Path]::ChangeExtension($SigningKey, ".bikey")
    if (!(Test-Path -LiteralPath $pub)) { throw "Missing public key $pub" }
    & (Join-Path $ToolsDirectory "Bin/DsUtils/DSSignFile.exe") $SigningKey $pbo
    if ($LASTEXITCODE -ne 0) { throw "Signing failed ($LASTEXITCODE)" }
    $keys = New-Item -ItemType Directory -Path (Join-Path $dest "../Keys") -Force
    Copy-Item -LiteralPath $pub -Destination $keys.FullName -Force
}
Get-ChildItem -LiteralPath $dest -Filter "DAFDeathmatch.pbo.*.bisign" | Remove-Item
Get-ChildItem -LiteralPath $temp.FullName -File | Where-Object { $_.Name -eq "DAFDeathmatch.pbo" -or $_.Name -like "DAFDeathmatch.pbo.*.bisign" } | Copy-Item -Destination $dest -Force
Get-FileHash -LiteralPath (Join-Path $dest "DAFDeathmatch.pbo")

