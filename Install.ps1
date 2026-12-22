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
$mod="$root/mods/EpicFightLeviLamina"
$pack="$folder/resource_packs/EpicFight"
$list="$folder/world_resource_packs.json"
$id='fb919a95-d73c-45b5-b423-5ccebfadc21c'
$state="$root/EpicFight Backups/$($found[0].Directory.Name)"
$marker="$state/active.txt"
foreach($path in @($mod,$pack,$list,$state)){
 if((Test-Path -LiteralPath $path) -and ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Linked destinations are unsupported.'}
}
# Preserve the distinction between an existing pack list and a fresh world
# with no list. A rollback must restore that exact original state.
function Restore-PackList([string]$BackupPath){
 $saved=Join-Path $BackupPath 'world_resource_packs.json'
 $absent=Join-Path $BackupPath 'world_resource_packs.absent'
 $hasSaved=Test-Path -LiteralPath $saved -PathType Leaf
 $hasAbsent=Test-Path -LiteralPath $absent -PathType Leaf
 if($hasSaved -eq $hasAbsent){throw 'Invalid pack list backup state.'}
 if($hasSaved){Copy-Item -LiteralPath $saved -Destination $list -Force}
 elseif(Test-Path -LiteralPath $list){Remove-Item -LiteralPath $list -Force}
}
if($Rollback){
 $previous=Get-Content -LiteralPath $marker -Raw
 if($previous -notmatch '^\d{17}$'){throw 'Invalid backup marker.'}
 $backup="$state/$previous"
 if((Test-Path -LiteralPath "$backup/world_resource_packs.json" -PathType Leaf) -eq (Test-Path -LiteralPath "$backup/world_resource_packs.absent" -PathType Leaf)){throw 'Invalid pack list backup state.'}
 if(!(Test-Path -LiteralPath $list -PathType Leaf)){throw 'Pack list missing. Restore manually to preserve changes.'}
 if((Get-FileHash -LiteralPath $list).Hash -ne (Get-FileHash "$backup/installed.json").Hash){throw 'Pack list changed. Restore manually to preserve changes.'}
 foreach($path in @($mod,$pack)){
  if(Test-Path -LiteralPath $path){Move-Item -LiteralPath $path -Destination $backup}
 }
 Restore-PackList $backup
 Move-Item -LiteralPath $marker -Destination $backup
 return
}
if((Test-Path -LiteralPath $marker) -or (Test-Path -LiteralPath $pack) -or (Test-Path -LiteralPath $mod)){throw 'Roll back or move the previous install outside the instance first.'}
if(Get-ChildItem -LiteralPath "$root/mods" -Recurse -Filter EpicFightLeviLamina.dll){throw 'Duplicate EpicFight DLL found.'}
$hadList=Test-Path -LiteralPath $list -PathType Leaf
$entries=@()
if($hadList){$entries=@(Get-Content -LiteralPath $list -Raw|ConvertFrom-Json|ForEach-Object {if($_){$_}})}
elseif(Test-Path -LiteralPath $list){throw 'Pack list path is not a file.'}
if($entries.pack_id -contains $id){throw 'This world already uses EpicFight.'}
$source="$PSScriptRoot/mods/EpicFightLeviLamina"
$resource="$PSScriptRoot/resource_packs/EpicFight"
foreach($file in @("$source/EpicFightLeviLamina.dll","$source/resources/animations.efac","$source/resources/armatures.efrg","$resource/animations/epicfight.animation.json")){
 if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw "Missing $file"}
}
$stamp=Get-Date -Format yyyyMMddHHmmssfff
$backup="$state/$stamp"
New-Item -ItemType Directory -Path $backup|Out-Null
if($hadList){Copy-Item -LiteralPath $list -Destination $backup}
else{[IO.File]::WriteAllText("$backup/world_resource_packs.absent",'absent')}
$entries+=@{pack_id=$id;version=@(0,1,7)}
[IO.File]::WriteAllText("$backup/installed.json",(ConvertTo-Json -InputObject $entries -Depth 8))
try{
 Copy-Item -LiteralPath $source -Destination $mod -Recurse
 [IO.Directory]::CreateDirectory("$folder/resource_packs")|Out-Null
 Copy-Item -LiteralPath $resource -Destination $pack -Recurse
 Copy-Item -LiteralPath "$backup/installed.json" -Destination $list -Force
 [IO.File]::WriteAllText($marker,$stamp)
}catch{
 Restore-PackList $backup
 foreach($path in @($mod,$pack)){if(Test-Path -LiteralPath $path){Move-Item -LiteralPath $path -Destination $backup}}
 throw
}
Write-Output "EpicFight is ready in $World. Backups are in $backup."
