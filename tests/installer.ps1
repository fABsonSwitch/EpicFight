# Exercise installation in a private fixture, never an existing game profile.
param([string] $Archive)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$work = Join-Path $repo ("build/installer-" + [guid]::NewGuid().ToString("N"))
$stage = "$work/package"
$instance = "$work/fixture"
$world = "$instance/Minecraft Bedrock/Users/local/games/com.mojang/minecraftWorlds/range"
$mod = "mods/fABs Epic Fight"
$pack = "resource_packs/EpicFight"
$items = "behavior_packs/EpicFight"

function Write-Fixture([string]$File, [string]$Value) {
    [IO.Directory]::CreateDirectory((Split-Path -Parent $File)) | Out-Null
    [IO.File]::WriteAllText($File, $Value)
}
function Assert-Rejected([scriptblock]$Action, [string]$Reason) {
    try { & $Action }
    catch {
        if ($_.Exception.Message.Contains($Reason)) { return }
        throw
    }
    throw "Expected rejection for $Reason"
}
function Test-SameFile([string]$A, [string]$B) {
    if ((Get-FileHash -LiteralPath $A).Hash -ne (Get-FileHash -LiteralPath $B).Hash) {
        throw "Mismatch in $B"
    }
}
if ($Archive) {
    Expand-Archive -LiteralPath $Archive -DestinationPath $stage
    Test-SameFile "$repo/Install.ps1" "$stage/Install.ps1"
    $native = Get-Content -Raw -LiteralPath "$stage/$mod/manifest.json" | ConvertFrom-Json
    if ("mods/$($native.name)" -cne $mod -or $native.entry -cne "EpicFightLeviLamina.dll" -or
        !(Test-Path -LiteralPath "$stage/$mod/$($native.entry)" -PathType Leaf)) { throw 'Native entry mismatch' }
    if (Test-Path -LiteralPath "$stage/mods/EpicFightLeviLamina") { throw 'Duplicate legacy mod folder' }
    foreach ($icon in @("$mod/icon.png","$pack/pack_icon.png","$items/pack_icon.png")) {
        Test-SameFile "$repo/icon.png" "$stage/$icon"
    }
} else {
    foreach ($file in @("$mod/EpicFightLeviLamina.dll", "$mod/resources/animations.efac",
                      "$mod/resources/armatures.efrg", "$mod/resources/mob.efrg", "$mod/resources/mob.efac",
                      "$pack/animations/epicfight.mobs.json", "$pack/animations/epicfight.animation.json",
                      "$items/manifest.json")) {
        Write-Fixture "$stage/$file" "fixture $file"
    }
    Copy-Item -LiteralPath "$repo/Install.ps1" -Destination $stage
}
Write-Fixture "$instance/.levilauncher/instance.json" '{"gameVersion":"1.26.60.05"}'
Write-Fixture "$instance/mods/LeviLamina/manifest.json" '{"version":"26.60.14"}'
Write-Fixture "$world/levelname.txt" 'Range'
$rp = "$world/world_resource_packs.json"
$bp = "$world/world_behavior_packs.json"
$original = '[{"pack_id":"original","version":[1,0,3]}]'
Write-Fixture $rp $original
$installer = "$stage/Install.ps1"
Assert-Rejected { & $installer -Instance $instance -World Missing } 'unique name'
foreach ($prior in @($false,$true)) {
    if ($prior) { Write-Fixture $bp $original }
    & $installer -Instance $instance -World Range | Out-Null
    foreach ($dir in @($mod,$pack,$items)) {
        $destination = if ($dir -eq $mod) { $instance } else { $world }
        $prefix = (Get-Item "$stage/$dir").FullName
        foreach ($source in Get-ChildItem -LiteralPath $prefix -Recurse -File) {
            $relative = $source.FullName.Substring($prefix.Length)
            Test-SameFile $source.FullName "$destination/$dir$relative"
        }
        if ($Archive -and $dir -ne $mod) {
            $manifest = Get-Content -Raw -LiteralPath "$stage/$dir/manifest.json" | ConvertFrom-Json
            $list = if ($dir -eq $pack) { $rp } else { $bp }
            $entries = @(Get-Content -Raw -LiteralPath $list | ConvertFrom-Json | ForEach-Object { $_ })
            $last = $entries[-1]
            if ($last.pack_id -ne $manifest.header.uuid -or ($last.version -join '.') -ne ($manifest.header.version -join '.')) {
                throw "Wrong pack reference for $dir"
            }
        }
    }
    Assert-Rejected { & $installer -Instance $instance -World Range } 'Roll back'
    $installed = [IO.File]::ReadAllText($rp)
    Write-Fixture $rp '[]'
    Assert-Rejected { & $installer -Instance $instance -World Range -Rollback } 'Pack list changed'
    Write-Fixture $rp $installed
    & $installer -Instance $instance -World Range -Rollback
    if ([IO.File]::ReadAllText($rp) -cne $original -or (Test-Path $bp) -ne $prior) { throw 'Pack list not restored' }
    if ($prior -and [IO.File]::ReadAllText($bp) -cne $original) { throw 'Behavior list not restored' }
    foreach ($path in @("$instance/$mod", "$world/$pack", "$world/$items")) {
        if (Test-Path -LiteralPath $path) { throw "Rollback left $path installed" }
    }
}
Write-Output 'Installer checks passed for both world layouts.'
