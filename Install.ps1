# Run from the extracted client ZIP with the game closed.
param([Parameter(Mandatory)][string]$Instance,[Parameter(Mandatory)][string]$World,[switch]$Rollback)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Instance).Path
if(Get-Process -Name Minecraft.Windows -ErrorAction SilentlyContinue){throw 'Close Minecraft before installing.'}
$game=Get-Content -LiteralPath "$root/.levilauncher/instance.json" -Raw|ConvertFrom-Json
$loader=Get-Content -LiteralPath "$root/mods/LeviLamina/manifest.json" -Raw|ConvertFrom-Json
if($game.gameVersion -ne '1.26.60.05' -or $loader.version -ne '26.60.14'){throw 'Requires Bedrock 1.26.60.05 and LeviLamina 26.60.14.'}
$found=@(Get-ChildItem -LiteralPath "$root/Minecraft Bedrock/Users" -Filter levelname.txt -File -Recurse |
 Where-Object {$_.Directory.Parent.Name -eq 'minecraftWorlds' -and (Get-Content -LiteralPath $_.FullName -Raw).Trim() -eq $World})
if($found.Count -ne 1){throw 'Use a unique name for your disposable test world.'}
$folder=$found[0].Directory.FullName
$mod="$root/mods/fABsEpicFight"
$pack="$folder/resource_packs/EpicFight"
$list="$folder/world_resource_packs.json"
$bp="$folder/behavior_packs/EpicFight"
$bpList="$folder/world_behavior_packs.json"
$bpId='c30a2816-b583-4159-974c-88fe88904adb'
$bpSource="$PSScriptRoot/behavior_packs/EpicFight"
$id='fb919a95-d73c-45b5-b423-5ccebfadc21c'
$state="$root/EpicFight Backups/$($found[0].Directory.Name)"
$marker="$state/active.txt"
foreach($path in @($mod,$pack,$list,$bp,$bpList,$state)){
 if((Test-Path -LiteralPath $path) -and ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Linked destinations are unsupported.'}
}
# Restore the exact previous resource-pack list state, including absence.
function Restore-ResourceList([string]$BackupPath){
 $saved=Join-Path $BackupPath 'world_resource_packs.json'
 $absent=Join-Path $BackupPath 'world_resource_packs.absent'
 $hasSaved=Test-Path -LiteralPath $saved -PathType Leaf
 $hasAbsent=Test-Path -LiteralPath $absent -PathType Leaf
 if($hasSaved -eq $hasAbsent){throw 'Invalid resource pack list backup state.'}
 if($hasSaved){Copy-Item -LiteralPath $saved -Destination $list -Force}
 elseif(Test-Path -LiteralPath $list){Remove-Item -LiteralPath $list -Force}
}
# Keep resource and behavior backups separate even though both directories are EpicFight.
function Move-InstalledFiles([string]$BackupPath){
 $moves=@(@{Path=$mod;Name='mod-removed'},@{Path=$pack;Name='resource-pack-removed'},@{Path=$bp;Name='behavior-pack-removed'})
 foreach($entry in $moves){
  if(Test-Path -LiteralPath $entry.Path){
   $destination=Join-Path $BackupPath $entry.Name
   if(Test-Path -LiteralPath $destination){throw "Backup destination already exists: $destination"}
  }
 }
 foreach($entry in $moves){
  if(Test-Path -LiteralPath $entry.Path){Move-Item -LiteralPath $entry.Path -Destination (Join-Path $BackupPath $entry.Name)}
 }
}
if($Rollback){
 $previous=Get-Content -LiteralPath $marker -Raw
 if($previous -notmatch '^\d{17}$'){throw 'Invalid backup marker.'}
 $backup="$state/$previous"
 if((Test-Path -LiteralPath "$backup/world_resource_packs.json" -PathType Leaf) -eq (Test-Path -LiteralPath "$backup/world_resource_packs.absent" -PathType Leaf)){throw 'Invalid resource pack list backup state.'}
 if(!(Test-Path -LiteralPath $list -PathType Leaf) -or !(Test-Path -LiteralPath $bpList -PathType Leaf)){throw 'Pack list missing. Restore manually to preserve changes.'}
 if((Get-FileHash -LiteralPath $list).Hash -ne (Get-FileHash "$backup/installed.json").Hash){throw 'Pack list changed. Restore manually to preserve changes.'}
 if((Get-FileHash -LiteralPath $bpList).Hash -ne (Get-FileHash "$backup/installed-bp.json").Hash){throw 'Behavior pack list changed.'}
 Move-InstalledFiles $backup
 Restore-ResourceList $backup
 if(Test-Path "$backup/world_behavior_packs.json"){Copy-Item "$backup/world_behavior_packs.json" $bpList -Force}
 else{Move-Item -LiteralPath $bpList -Destination "$backup/removed-bp.json"}
 Move-Item -LiteralPath $marker -Destination $backup
 return
}
if((Test-Path -LiteralPath $bp) -or (Test-Path -LiteralPath $marker) -or (Test-Path -LiteralPath $pack) -or (Test-Path -LiteralPath $mod)){throw 'Roll back or move the previous install outside the instance first.'}
if(Get-ChildItem -LiteralPath "$root/mods" -File -Recurse -Filter *.dll | Where-Object { $_.Name -in 'EpicFightLeviLamina.dll','fABsEpicFight.dll' }){throw 'Duplicate EpicFight DLL found.'}
$hadList=Test-Path -LiteralPath $list -PathType Leaf
$entries=@()
if($hadList){$entries=@(Get-Content -LiteralPath $list -Raw|ConvertFrom-Json|ForEach-Object {if($_){$_}})}
elseif(Test-Path -LiteralPath $list){throw 'Resource pack list path is not a file.'}
if($entries.pack_id -contains $id){throw 'This world already uses EpicFight.'}
$source="$PSScriptRoot/mods/fABsEpicFight"
$resource="$PSScriptRoot/resource_packs/EpicFight"
foreach($file in @("$bpSource/manifest.json","$source/fABsEpicFight.dll","$source/resources/animations.efac","$source/resources/mob.efac","$source/resources/mob.efrg","$resource/animations/epicfight.mobs.json","$source/resources/armatures.efrg","$resource/animations/epicfight.animation.json")){
 if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw "Missing $file"}
}
$behaviors=@()
if(Test-Path $bpList){
 $behaviors=@(Get-Content -LiteralPath $bpList -Raw|ConvertFrom-Json|ForEach-Object {if($_){$_}})
 if($behaviors.pack_id -contains $bpId){throw 'World already has the weapon pack.'}
}
$stamp=Get-Date -Format yyyyMMddHHmmssfff
$backup="$state/$stamp"
New-Item -ItemType Directory -Path $backup|Out-Null
if($hadList){Copy-Item -LiteralPath $list -Destination $backup}
else{[IO.File]::WriteAllText("$backup/world_resource_packs.absent",'absent')}
if(Test-Path $bpList){Copy-Item -LiteralPath $bpList -Destination $backup}
$behaviors+=@{pack_id=$bpId;version=@(1,0,0)}
[IO.File]::WriteAllText("$backup/installed-bp.json",(ConvertTo-Json -InputObject $behaviors -Depth 8))
$entries+=@{pack_id=$id;version=@(1,0,0)}
[IO.File]::WriteAllText("$backup/installed.json",(ConvertTo-Json -InputObject $entries -Depth 8))
try{
 Copy-Item -LiteralPath $source -Destination $mod -Recurse
 [IO.Directory]::CreateDirectory("$folder/resource_packs")|Out-Null
 Copy-Item -LiteralPath $resource -Destination $pack -Recurse
 [IO.Directory]::CreateDirectory("$folder/behavior_packs")|Out-Null
 Copy-Item -LiteralPath $bpSource -Destination $bp -Recurse
 Copy-Item -LiteralPath "$backup/installed-bp.json" -Destination $bpList -Force
 Copy-Item -LiteralPath "$backup/installed.json" -Destination $list -Force
 [IO.File]::WriteAllText($marker,$stamp)
}catch{
 Restore-ResourceList $backup
 if(Test-Path "$backup/world_behavior_packs.json"){Copy-Item "$backup/world_behavior_packs.json" $bpList -Force}
 elseif(Test-Path $bpList){Move-Item -LiteralPath $bpList -Destination "$backup/removed-bp.json"}
 Move-InstalledFiles $backup
 throw
}
Write-Output "EpicFight is ready in $World. Backups are in $backup."
