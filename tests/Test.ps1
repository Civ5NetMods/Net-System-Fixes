param([Parameter(Mandatory)][string]$Game,[string]$Loader,[string]$LLVM=$env:CIV5_LLVM,[switch]$Release)
$ErrorActionPreference='Stop'
if(!$Loader){
 $parent=Split-Path (Split-Path $PSScriptRoot)
 $Loader=Join-Path $parent 'Net-Mod-Loader'
 if(!(Test-Path -LiteralPath $Loader)){$Loader=Join-Path $parent 'civ5-mod-loader'}
}
$Loader=(Resolve-Path $Loader).Path
if(!$LLVM){$LLVM=Split-Path (Get-Command llvm-dlltool.exe).Source}
. "$Loader\tests\LuaVM.ps1" -Game $Game
$flavor=if($Release){'official'}else{'lab'}
$out=[IO.Path]::GetFullPath("$PSScriptRoot\..\out\$flavor")
$dll=(Get-Item -LiteralPath "$out\package\Net System Fixes (v 1)\Civ5NetSystemFixes.dll").FullName
$ui=Join-Path (Split-Path $dll) 'C5MLNetSystemFixesInGame'
if(([xml][IO.File]::ReadAllText("$ui.xml")).Context.Name -cne 'C5MLNetSystemFixesInGame'){throw 'Invalid InGame context'}
[PathVM]::Check([IO.File]::ReadAllText("$PSScriptRoot\ScoreList.lua").Replace('@GAME@',$Game).Replace('@UI@',$ui))
[PathVM]::Check([IO.File]::ReadAllText("$PSScriptRoot\CityState.lua").Replace('@UI@',$ui).Replace('@GAME@',$Game))
if([Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($dll)) -match 'GetPrivateProfile'){
 throw 'Resync recovery must work without reading an INI file'
}
Push-Location $out
try{
 ('#define RELEASE_PATH L"'+$dll.Replace('\','\\')+'"')|Set-Content Paths.h -Encoding UTF8
 "#define MODULE_PATH L`"$($out.Replace('\','\\'))\\PolicyFixture.dll`"" | Add-Content Paths.h -Encoding UTF8
 & "$LLVM\clang.exe" --target=i686-pc-windows-msvc -std=c11 -O2 -ffreestanding -Wall -Wextra -Werror -I "$Loader\src" -c "$PSScriptRoot\PolicyFixture.c" -o PolicyFixture.o
 if($LASTEXITCODE){throw 'Compile isolated policy fixture'}
 & "$LLVM\ld.lld.exe" -flavor link /dll /noentry /machine:x86 /nodefaultlib /out:PolicyFixture.dll PolicyFixture.o Lua.lib Kernel.lib User.lib Shell.lib
 if($LASTEXITCODE){throw 'Link policy fixture'}
 # A data-only test library provides a distinct base for the simulated caller.
 "#define TEST_CORE L`"$($out.Replace('\','\\'))\\fixture\\CvGameCore_Expansion2.dll`"" | Add-Content Paths.h -Encoding UTF8
 [void][IO.Directory]::CreateDirectory("$out\fixture")
 '__declspec(dllexport) unsigned char fixture[0xd5800];'|Set-Content Fixture.c -Encoding ASCII
 & "$LLVM\clang.exe" --target=i686-pc-windows-msvc -ffreestanding -c Fixture.c -o Fixture.o
 if($LASTEXITCODE){throw 'Compile data fixture'}
 & "$LLVM\ld.lld.exe" -flavor link /dll /noentry /machine:x86 /nodefaultlib /out:fixture\CvGameCore_Expansion2.dll Fixture.o
 if($LASTEXITCODE){throw 'Link data fixture'}
 $api=[IO.File]::ReadAllText("$Loader\src\ModuleRuntime.h")
 $names=[regex]::Matches($api,'\b(luaL?_\w+)\(') | ForEach-Object {$_.Groups[1].Value} | Sort-Object -Unique
 (@('LIBRARY lua51_Win32.dll','EXPORTS')+$names)|Set-Content TestLua.def -Encoding ASCII
 @('LIBRARY kernel32.dll','EXPORTS','LoadLibraryW@4','GetModuleHandleW@4','GetProcAddress@8','FreeLibrary@4')|Set-Content TestWin.def -Encoding ASCII
 foreach($lib in 'TestLua','TestWin'){
    & "$LLVM\llvm-dlltool.exe" -m i386 -k -d "$lib.def" -l "$lib.lib"
    if($LASTEXITCODE){throw 'Test imports'}
 }
 & "$LLVM\clang.exe" --target=i686-pc-windows-msvc -std=c11 -O2 -ffreestanding -Wall -Wextra -Werror -I "$Loader\src" -I $out -c "$PSScriptRoot\Host.c" -o Host.o
 if($LASTEXITCODE){throw 'Compile test'}
 & "$LLVM\clang.exe" --target=i686-pc-windows-msvc -std=c11 -O2 -ffreestanding -Wall -Wextra -Werror -I "$Loader\src" -c "$PSScriptRoot\Background.c" -o Background.o
 if($LASTEXITCODE){throw 'Compile background test'}
 & "$LLVM\ld.lld.exe" -flavor link /dll /noentry /machine:x86 /nodefaultlib /dynamicbase /nxcompat /out:TestHost.dll Host.o Background.o TestWin.lib TestLua.lib
 if($LASTEXITCODE){throw 'Link test'}
 $result=[PathVM]::Check("local f=assert(package.loadlib([[$out\TestHost.dll]],'test'));return tostring(f())")
 if([int]$result -gt 6000){throw "Check failed at TurnCases.h line $([int]$result-6000)"}
 if([int]$result -gt 5000){throw "Check failed at ReadyDropCases.h line $([int]$result-5000)"}
 if([int]$result -gt 4000){throw "Check failed at OrderedCases.h line $([int]$result-4000)"}
 if([int]$result -gt 3000){throw "Check failed at WakeCases.h line $([int]$result-3000)"}
 if([int]$result -gt 2000){throw "Check failed at RecoveryCases.h line $([int]$result-2000)"}
 if([int]$result -gt 1000){throw "Check failed at Background.c line $([int]$result-1000)"}
 if($result -ne '0'){throw "Check failed at Host.c line $result"}
 'PASS DX9 background frame cadence, queues, disconnect, clock wrap, busy core, independent frame and timer bindings'
 'PASS minimized host reload, 1094 ticks, transition, guest loss, local ready and foreground handoff'
 'PASS silent resync, single recovery outcome, late barrier, stalled RNG, roster and completion'
 'PASS resync join refusal before Ready, unchanged handshake, room swap, exit, host migration and both filter orders'
 'PASS delayed options and comparison, turn change during delivery, toggle deadlines without frames'
 'PASS ready departure, two option batches, one host AI retry, natural progress and changed roster guards'
 'PASS hot Flush poll, clock wrap, local duplicate burst, distinct remote channel and unchanged real replies'
 'PASS automatic recovery without INI, independent recovery and ordering group conflicts'
 'PASS single targeted timer retry, fresh guest steps, pauses, late confirmations, cancellation and room changes'
 'PASS ordered host readiness, late signal, timeout, cancellation, fallback, reentry, host slot change and unavailable path'
 'PASS post-barrier retry, one missing comparison, real host identity, stale AI, late response and partial compatibility'
 'PASS 12 ABI 1/2 load/unload cycles, optional frame failure, 1.2M timer updates, reset, ordering, generations, capacity, malformed offsets, active and stale callbacks'
}finally{Pop-Location}
