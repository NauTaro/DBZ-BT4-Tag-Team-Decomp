@echo off
setlocal
set "BT4_RESTART_ROOT=%~dp0"
powershell.exe -NoProfile -Command "$target = Join-Path $env:BT4_RESTART_ROOT 'BT4decomp.exe'; if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { throw 'BT4decomp.exe was not found next to this launcher.' }; $active = @(Get-Process -Name BT4decomp -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $target }); foreach ($game in $active) { try { Stop-Process -InputObject $game -Force -ErrorAction Stop; if (-not $game.WaitForExit(5000)) { throw 'BT4 did not exit.' } } catch { if (-not $game.HasExited) { throw } } }; Start-Process -FilePath $target -WorkingDirectory $env:BT4_RESTART_ROOT"
if errorlevel 1 pause
