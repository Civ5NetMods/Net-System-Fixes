param([string]$Loader,[string]$LLVM=$env:CIV5_LLVM,[switch]$Release)
$ErrorActionPreference='Stop'
if(!$Loader){
 $parent=Split-Path (Split-Path $PSScriptRoot)
 $Loader=Join-Path $parent 'Net-Mod-Loader'
 if(!(Test-Path -LiteralPath $Loader)){$Loader=Join-Path $parent 'civ5-mod-loader'}
}
if(!$LLVM){$LLVM=Split-Path (Get-Command llvm-dlltool.exe).Source}
$Loader=(Resolve-Path $Loader).Path
$flavor=if($Release){'official'}else{'lab'}
$out=[IO.Path]::GetFullPath("$PSScriptRoot\..\out\$flavor")
$pkg="$out\package\Net System Fixes (v 1)"
[void][IO.Directory]::CreateDirectory($pkg)
$meta=[xml][IO.File]::ReadAllText("$PSScriptRoot\NetSystemFixes.modinfo")
$contexts=@('C5MLNetSystemFixesInGame.lua','C5MLNetSystemFixesInGame.xml')
$files=$contexts+@('Civ5NetSystemFixes.dll','C5ML.module')
if($meta.Mod.version -cne '1' -or $meta.Mod.Properties.Name -cne 'Net System Fixes' -or
   (Compare-Object $files @($meta.Mod.Files.File | ForEach-Object {$_.InnerText}) -CaseSensitive) -or
   $meta.Mod.Properties.Civ5NetMods -ne '1' -or $meta.Mod.Properties.ModuleVersion -cnotmatch '^[1-9][0-9]*$' -or
   $meta.Mod.Properties.ReleaseVersion -cnotmatch '^(0|[1-9][0-9]{0,3})(\.(0|[1-9][0-9]{0,3})){2}$'){throw 'Invalid module metadata'}
$utf=[Text.UTF8Encoding]::new($false)
Push-Location -LiteralPath $out
try{
 @('LIBRARY lua51_Win32.dll','EXPORTS','lua_createtable','lua_pushinteger','lua_pushcclosure','lua_setfield') | Set-Content Lua.def -Encoding ASCII
 & "$LLVM\llvm-dlltool.exe" -m i386 -k -d Lua.def -l Lua.lib
 if($LASTEXITCODE){throw 'Lua import'}
 @('LIBRARY kernel32.dll','EXPORTS','VirtualQuery@12','GetModuleHandleW@4','GetTickCount@0','CreateFileW@28','WriteFile@20','CloseHandle@4',
   'GetCurrentThreadId@0','Sleep@4') | Set-Content Kernel.def -Encoding ASCII
 & "$LLVM\llvm-dlltool.exe" -m i386 -k -d Kernel.def -l Kernel.lib
 if($LASTEXITCODE){throw 'Kernel import'}
 @('LIBRARY user32.dll','EXPORTS','GetActiveWindow@0','IsIconic@4') | Set-Content User.def -Encoding ASCII
 @('LIBRARY shell32.dll','EXPORTS','SHGetFolderPathW@20') | Set-Content Shell.def -Encoding ASCII
 foreach($lib in 'User','Shell'){
   & "$LLVM\llvm-dlltool.exe" -m i386 -k -d "$lib.def" -l "$lib.lib"
   if($LASTEXITCODE){throw "$lib import"}
 }
 & "$LLVM\clang.exe" --target=i686-pc-windows-msvc -std=c11 -O2 -ffreestanding -Wall -Wextra -Werror -I "$Loader\src" -c "$PSScriptRoot\Module.c" -o Module.o
 if($LASTEXITCODE){throw 'Module compile'}
 & "$LLVM\ld.lld.exe" -flavor link /dll /noentry /machine:x86 /nodefaultlib /dynamicbase /nxcompat /Brepro /implib:Module.lib "/out:$pkg\Civ5NetSystemFixes.dll" Module.o Lua.lib Kernel.lib User.lib Shell.lib
 if($LASTEXITCODE){throw 'Module link'}
 . "$Loader\src\Sign.ps1"
 foreach($file in $contexts){Copy-Item -LiteralPath "$PSScriptRoot\$file" -Destination $pkg -Force}
 Write-ModuleRecord -Path $pkg -Id NetSystemFixes -Name $meta.Mod.Properties.Name -Version ([int]$meta.Mod.Properties.ModuleVersion) -Managed -Release:$Release
 foreach($file in $meta.Mod.Files.File){
    $file.SetAttribute('md5',(Get-FileHash -LiteralPath (Join-Path $pkg $file.InnerText) -Algorithm MD5).Hash)
 }
 Add-ModuleIcon -Metadata $meta -Path $pkg -Source "$PSScriptRoot\Icon.dds" -Release:$Release
 [IO.File]::WriteAllText("$pkg\NetSystemFixes.modinfo",$meta.OuterXml,$utf)
 if(@(Get-ChildItem -LiteralPath $pkg -Force).Count -ne ($files.Count+1)){throw 'Unexpected package contents'}
 Add-Type -AssemblyName System.IO.Compression,System.IO.Compression.FileSystem
 $stage="$out\build-$([guid]::NewGuid().ToString('N'))"
 [void][IO.Directory]::CreateDirectory($stage)
 $zip="$stage\NetSystemFixes.zip"
 $archive=[IO.Compression.ZipFile]::Open($zip,[IO.Compression.ZipArchiveMode]::Create)
 try{
   foreach($item in Get-ChildItem -LiteralPath $pkg -File){
     [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$item.FullName,("Net System Fixes (v 1)/"+$item.Name))
   }
 }finally{$archive.Dispose()}
 # Validate with the loader without changing its live update catalog.
 if($Release){
   Add-Type -Path "$Loader\installer\ModulePackage.cs","$Loader\installer\WorkshopUpdate.cs","$Loader\installer\VersionCatalog.cs" -ReferencedAssemblies System.dll,System.Core.dll,System.Xml.dll,System.IO.Compression.dll,System.Web.Extensions.dll
   $pin=(Get-ReleaseChannel).modulePublicKey
   $verified=[ModulePackage]::ValidateArchive('NetSystemFixes',[IO.File]::ReadAllBytes($zip),$pin)
   if($verified -ne [int]$meta.Mod.Properties.ModuleVersion){throw 'Unexpected signed module version'}
   if([ModulePackage]::Repository('Civ5NetMods/Net-Mod-Loader','NetSystemFixes') -cne 'Civ5NetMods/Net-System-Fixes'){throw 'Unexpected repository'}
 }else{
   & "$Loader\installer\StageModule.ps1" -Id NetSystemFixes -Archive $zip -AboutFile "$PSScriptRoot\About.json" -ReleaseVersion $meta.Mod.Properties.ReleaseVersion
 }
 $target="$out\NetSystemFixes.zip"
 [IO.File]::Copy($zip,$target,$true)
 $hash=(Get-FileHash -LiteralPath $target).Hash
 [IO.File]::WriteAllText("$target.sha256","$hash  NetSystemFixes.zip"+[char]10,$utf)
 "PASS $flavor Net System Fixes v$($meta.Mod.Properties.ReleaseVersion) $hash"
}finally{Pop-Location}
