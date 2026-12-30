@echo off
setlocal EnableDelayedExpansion
title Refuel mod - uninstall
cd /d "%~dp0"
set "L=%~1"
if not defined L (
 echo  Close the game and its launcher first.
 echo  Drop your launcher folder here, then press Enter:
 set /p "L=> "
)
if not defined L goto fin
set "L=!L:"=!"
set "B="
for %%d in ("!L!\native\native" "!L!\native" "!L!\bin" "!L!") do if not defined B if exist "%%~d\plugins\plein_essence.asi" set "B=%%~d\plugins"
if not defined B (echo  The refuel mod was not found in "!L!". & goto fin)
del "!B!\plein_essence.asi" || goto fin
if exist "!B!\plein_essence.asi" (echo  ERROR: close the game and its launcher, then try again. & goto fin)
for %%f in (plein_essence.ini plein_essence.new.ini plein_essence.log) do if exist "!B!\%%f" del "!B!\%%f"
for %%f in (files\plein_essence\*) do if exist "!B!\plein_essence\%%~nxf" del "!B!\plein_essence\%%~nxf"
rd "!B!\plein_essence" 2>nul
echo  Refuel mod removed. If you added the opening flaps, run Uninstall-flaps.bat too.
:fin
echo.
if "%~2"=="" pause
