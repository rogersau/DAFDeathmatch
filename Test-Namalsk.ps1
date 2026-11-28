param(
    [Parameter(Mandatory)] [string] $NamalskMission,
    [string] $SteamApps = "${env:ProgramFiles(x86)}\Steam\steamapps",
    [int] $Port = 2557,
    [int] $TimeoutSeconds = 90
)
$ErrorActionPreference = "Stop"
$server = Join-Path $SteamApps "common/DayZServer"
$island = Join-Path $SteamApps "workshop/content/221100/2289456201"
$mod = Join-Path $PSScriptRoot "dist/@DAFDeathmatch"
foreach ($required in (Join-Path $mod "Addons/DAFDeathmatch.pbo"), (Join-Path $NamalskMission "cfgeconomycore.xml"), (Join-Path $island "Addons")) {
    if (!(Test-Path -LiteralPath $required)) { throw "Missing $required" }
}
$id = [guid]::NewGuid().ToString("N")
$profile = New-Item -Type Directory -Path (Join-Path $PSScriptRoot "build/smoke-$id")
$missionName = "daf-smoke-$id.namalsk"
$missionRoot = (Resolve-Path -LiteralPath (Join-Path $server "mpmissions")).Path
$mission = New-Item -Type Directory -Path (Join-Path $missionRoot $missionName)
$process = $null
try {
    Get-ChildItem -LiteralPath $NamalskMission -File | Where-Object { $_.Extension -in ".xml",".map",".json" -and $_.Name -ne "cfgeffectarea.json" } | Copy-Item -Destination $mission.FullName
    foreach ($dir in "db","env") {
        Copy-Item -LiteralPath (Join-Path $NamalskMission $dir) -Destination $mission.FullName -Recurse
    }
    '{"Areas":[],"SafePositions":[]}' | Set-Content (Join-Path $mission.FullName "cfgeffectarea.json")
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "mpmissions/deathmatch.namalsk/init.c") -Destination $mission.FullName
    $cfg = Join-Path $profile.FullName "server.cfg"
    $be = New-Item -Type Directory -Path (Join-Path $profile.FullName "BattlEye")
    @"
hostname = "DAF local smoke";
password = "$id";
maxPlayers = 2;
verifySignatures = 0;
BattlEye = 0;
instanceId = 56;
steamQueryPort = $($Port + 4);
storageAutoFix = 1;
class Missions
{
    class DayZ
    {
        template = "$missionName";
    };
};
"@ | Set-Content -LiteralPath $cfg
    $start = [Diagnostics.ProcessStartInfo]::new((Join-Path $server "DayZServer_x64.exe"))
    $start.WorkingDirectory = $server
    $start.UseShellExecute = $false
    $start.CreateNoWindow = $true
    $start.WindowStyle = [Diagnostics.ProcessWindowStyle]::Hidden
    foreach ($arg in "-config=$cfg","-port=$Port","-profiles=$($profile.FullName)","-mod=$island;$mod","-doLogs","-adminLog","-BEpath=$($be.FullName)") { $start.ArgumentList.Add($arg) }
    $process = [Diagnostics.Process]::Start($start)
    $stopAt = [DateTime]::UtcNow.AddSeconds($TimeoutSeconds)
    do {
        Start-Sleep -Seconds 1
        $log = Get-ChildItem -LiteralPath $profile.FullName -Filter "script*.log" | Select-Object -First 1
        if ($log) {
            $body = Get-Content -LiteralPath $log.FullName -Raw
            if ($body -match "SCRIPT\s+\(E\)|Can't compile|DAFDeathmatch config warning:") { throw "Script/config error in $($log.FullName)" }
            if ($body -match 'DAFDeathmatch: loaded 34 arenas' -and $body -match 'enabledArenas=31' -and $body -match 'round started in arena') {
                Write-Output "Passed on a fresh profile with 34 arenas, 31 enabled. $($log.FullName)"
                return
            }
        }
        if ($process.HasExited) { throw "Server exited before starting the match. $profile" }
    } while ([DateTime]::UtcNow -lt $stopAt)
    throw "Server startup timed out. $profile"
} finally {
    if ($process -and !$process.HasExited) { $process.Kill(); $process.WaitForExit() }
    if ($mission.Parent.FullName -eq $missionRoot -and $mission.Name -eq $missionName) {
        Remove-Item -LiteralPath $mission.FullName -Recurse -Force
    }
}

