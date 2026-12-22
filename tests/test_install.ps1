# Run with PowerShell on Windows, without Minecraft running.
$ErrorActionPreference='Stop'
$work=Join-Path ([IO.Path]::GetTempPath()) ("epic-install-test-"+[guid]::NewGuid())
$instance=Join-Path $work 'instance'
$kit=Join-Path $work 'kit'
$world=Join-Path $instance 'Minecraft Bedrock/Users/test/games/com.mojang/minecraftWorlds/test'
$list=Join-Path $world 'world_resource_packs.json'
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
 Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../Install.ps1') -Destination $kit
 $installer=Join-Path $kit 'Install.ps1'
 & $installer -Instance $instance -World Test
 $entries=@(Get-Content -LiteralPath $list -Raw|ConvertFrom-Json)
 Check ($entries.Count -eq 1 -and $entries[0].pack_id -eq $id) 'Missing installed pack'
 Check ((Test-Path -LiteralPath $mod) -and (Test-Path -LiteralPath $pack)) 'Incomplete install'
 & $installer -Instance $instance -World Test -Rollback
 Check (!(Test-Path -LiteralPath $list)) 'Fresh world rollback must remove created list'
 Check (!(Test-Path -LiteralPath $mod) -and !(Test-Path -LiteralPath $pack)) 'Rollback left installed files'
 $original='[{"pack_id":"c6d5c579-8e13-488f-949d-c5416b420f03","version":[1,2,3]}]'
 Put $list $original
 Start-Sleep -Milliseconds 5
 & $installer -Instance $instance -World Test
 $entries=@(Get-Content -LiteralPath $list -Raw|ConvertFrom-Json)
 Check ($entries.Count -eq 2 -and $entries[1].pack_id -eq $id) 'Previous pack not preserved'
 $installed=Get-Content -LiteralPath $list -Raw
 Put $list '[]'
 $refused=$false
 try{& $installer -Instance $instance -World Test -Rollback}catch{$refused=$true}
 Check $refused 'Rollback must refuse changed pack list'
 Check (Test-Path -LiteralPath $mod) 'Refused rollback modified mod'
 Put $list $installed
 & $installer -Instance $instance -World Test -Rollback
 Check ((Get-Content -LiteralPath $list -Raw) -ceq $original) 'Original list not restored'
 Write-Output 'Installer pack-list regression passed'
}finally{
 if(Test-Path -LiteralPath $work){Remove-Item -LiteralPath $work -Recurse -Force}
}
