# Build and test

Use Windows PowerShell 5.1, Node.js and LLVM with clang, llvm-dlltool and ld.lld for Windows x86. Set `CIV5_LLVM` to the LLVM bin directory. Keep [Net Mod Loader](https://github.com/Civ5NetMods/Net-Mod-Loader) v0.9.9 in a sibling folder named `Net-Mod-Loader` or `civ5-mod-loader`, or pass `-Loader` to both PowerShell scripts.

Run these commands from the repository root with `$game` set to the Steam installation directory. The profile checks read the game executables and original BNW GameCore DLL. The tests use the game's Lua runtime and a synthetic host. They do not launch Civ V or install anything.

~~~powershell
$game = (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 8930').InstallLocation
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\src\Build.ps1
node .\tests\Profiles.cjs $game
& "$env:WINDIR\SysWOW64\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy RemoteSigned -File .\tests\Test.ps1 -Game $game
~~~

The development archive is `out/lab/NetSystemFixes.zip`. Use a development loader built with the same test key.

## Release candidate

Maintainers with the Civ5NetMods module signing key can append `-Release` to both PowerShell commands above. Run the profile checks too. The official build verifies the ZIP with the loader's module verifier. It writes `NetSystemFixes.zip` and its SHA-256 checksum under `out/official`.

After testing the official build, run the following command to package and recheck the same three files for Steam.

~~~powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\workshop\Package.ps1
~~~

The Workshop archive is `out/workshop/Net System Fixes.civ5mod`. Keep the Workshop version at 1. The loader compares the integer `ModuleVersion` for updates. GitHub uses the `ReleaseVersion` with a leading `v` as its tag and `NetSystemFixes.zip` as its asset name.

Building and packaging leave the loader catalog unchanged. Follow the [loader release procedure](https://github.com/Civ5NetMods/Net-Mod-Loader/blob/main/docs/UPDATES.ru.md) to stage a catalog entry during publication. Use product ID `NetSystemFixes` and the real Steam item ID once available.

## Manual verification

- In DX9, start a multiplayer match, wait for the map and minimize the fullscreen window. Have another player move a unit and advance the turn. Restore the window and compare game state. Repeat. Check `Logs/NetSystemFixes.log` for background steps and the final count. The background path runs at most 20 times per second while the Direct3D device is lost.
- On a host with a turn timer, observe a real resync in DX9 and DX10/11. Record whether the host remains responsive, the timer resumes and all players can take the next turn. Synthetic queue tests cannot establish this result.
- The timer handler also runs outside resync. It preserves unrelated events and drops a new timer display update if the buffer is full and the last record cannot be replaced. Check the timer reset between turns.
