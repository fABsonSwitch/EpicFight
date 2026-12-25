# Run with PowerShell on Windows, without Minecraft running.
$ErrorActionPreference='Stop'
$work=Join-Path ([IO.Path]::GetTempPath()) ("epic-install-test-"+[guid]::NewGuid())
$instance=Join-Path $work 'instance'
$kit=Join-Path $work 'kit'
$world=Join-Path $instance 'Minecraft Bedrock/Users/test/games/com.mojang/minecraftWorlds/test'
$list=Join-Path $world 'world_resource_packs.json'
$bpList=Join-Path $world 'world_behavior_packs.json'
$bp=Join-Path $world 'behavior_packs/EpicFight'
$bpId='c30a2816-b583-4159-974c-88fe88904adb'
$mod=Join-Path $instance 'mods/EpicFightLeviLamina'
$pack=Join-Path $world 'resource_packs/EpicFight'
$id='fb919a95-d73c-45b5-b423-5ccebfadc21c'
function Put([string]$Path,[string]$Value){
 [IO.Directory]::CreateDirectory((Split-Path -Parent $Path))|Out-Null
 [IO.File]::WriteAllText($Path,$Value)
}
function Check([bool]$Condition,[string]$Message){if(!$Condition){throw $Message}}
try{
 Put "$instance/.levilauncher/instance.json" '{"gameVersion":"1.26.60.05"}'
 Put "$instance/mods/LeviLamina/manifest.json" '{"version":"26.60.14"}'
 Put "$world/levelname.txt" 'Test'
 Put "$kit/mods/EpicFightLeviLamina/EpicFightLeviLamina.dll" 'fixture'
 Put "$kit/mods/EpicFightLeviLamina/resources/animations.efac" 'fixture'
 Put "$kit/mods/EpicFightLeviLamina/resources/armatures.efrg" 'fixture'
 Put "$kit/resource_packs/EpicFight/animations/epicfight.animation.json" '{}'
 Put "$kit/mods/EpicFightLeviLamina/resources/mob.efac" 'fixture'
 Put "$kit/mods/EpicFightLeviLamina/resources/mob.efrg" 'fixture'
 Put "$kit/resource_packs/EpicFight/animations/epicfight.mobs.json" '{}'
 Put "$kit/behavior_packs/EpicFight/manifest.json" '{}'
 Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../Install.ps1') -Destination $kit
 $installer=Join-Path $kit 'Install.ps1'
 & $installer -Instance $instance -World Test
 $entries=@(Get-Content -LiteralPath $list -Raw|ConvertFrom-Json|ForEach-Object {$_})
 Check ($entries.Count -eq 1 -and $entries[0].pack_id -eq $id) 'Missing installed pack'
 $bpEntries=@(Get-Content -LiteralPath $bpList -Raw|ConvertFrom-Json|ForEach-Object {$_})
 Check ($bpEntries.Count -eq 1 -and $bpEntries[0].pack_id -eq $bpId) 'Missing installed behavior pack'
 Check ((Test-Path -LiteralPath $mod) -and (Test-Path -LiteralPath $pack) -and (Test-Path -LiteralPath $bp)) 'Incomplete install'
 & $installer -Instance $instance -World Test -Rollback
 Check (!(Test-Path -LiteralPath $list) -and !(Test-Path -LiteralPath $bpList)) 'Fresh world rollback must remove both created lists'
 Check (!(Test-Path -LiteralPath $mod) -and !(Test-Path -LiteralPath $pack) -and !(Test-Path -LiteralPath $bp)) 'Rollback left installed files'
 $backupRoot=Join-Path $instance 'EpicFight Backups/test'
 $backups=@(Get-ChildItem -LiteralPath $backupRoot -Directory)
 Check ($backups.Count -eq 1) 'Expected exactly one rollback backup'
 $backup=$backups[0].FullName
 Check (Test-Path -LiteralPath "$backup/mod-removed/EpicFightLeviLamina.dll") 'Missing mod backup'
 Check (Test-Path -LiteralPath "$backup/resource-pack-removed/animations/epicfight.animation.json") 'Missing separate resource pack backup'
 Check (Test-Path -LiteralPath "$backup/behavior-pack-removed/manifest.json") 'Missing separate behavior pack backup'
 $original='[{"pack_id":"c6d5c579-8e13-488f-949d-c5416b420f03","version":[1,2,3]}]'
 Put $list $original
 Put $bpList $original
 Start-Sleep -Milliseconds 5
 & $installer -Instance $instance -World Test
 $entries=@(Get-Content -LiteralPath $list -Raw|ConvertFrom-Json|ForEach-Object {$_})
 Check ($entries.Count -eq 2 -and $entries[1].pack_id -eq $id) 'Previous pack not preserved'
 $bpEntries=@(Get-Content -LiteralPath $bpList -Raw|ConvertFrom-Json|ForEach-Object {$_})
 Check ($bpEntries.Count -eq 2 -and $bpEntries[1].pack_id -eq $bpId) 'Previous behavior pack not preserved'
 $installed=Get-Content -LiteralPath $list -Raw
 $installedBp=Get-Content -LiteralPath $bpList -Raw
 Put $list '[]'
 $refused=$false
 try{& $installer -Instance $instance -World Test -Rollback}catch{$refused=$true}
 Check $refused 'Rollback must refuse changed pack list'
 Check (Test-Path -LiteralPath $mod) 'Refused rollback modified mod'
 Put $list $installed
 Put $bpList '[]'
 $refused=$false
 try{& $installer -Instance $instance -World Test -Rollback}catch{$refused=$true}
 Check $refused 'Rollback must refuse changed behavior pack list'
 Check ((Test-Path -LiteralPath $mod) -and (Test-Path -LiteralPath $bp)) 'Refused rollback modified installation'
 Put $bpList $installedBp
 & $installer -Instance $instance -World Test -Rollback
 Check ((Get-Content -LiteralPath $list -Raw) -ceq $original) 'Original list not restored'
 Check ((Get-Content -LiteralPath $bpList -Raw) -ceq $original) 'Original behavior list not restored'
 Write-Output 'Installer pack-list regression passed'
}finally{
 if(Test-Path -LiteralPath $work){Remove-Item -LiteralPath $work -Recurse -Force}
}
