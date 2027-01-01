@echo off
setlocal EnableDelayedExpansion
title Refuel mod - install
cd /d "%~dp0"
echo.
echo  REFUEL MOD 1.8.1 for GTA VI
echo  ---------------------------
if not exist "files\plein_essence.asi" (echo  Unzip the whole folder first. & goto fin)
set "L=%~1"
if not defined L (
 echo  Close the game and its launcher first.
 echo.
 echo  Drop your launcher folder here ^(Suspect, CNF, LMB, Tequila, Hustler, BEER...^), then press Enter:
 set /p "L=> "
)
if not defined L goto fin
set "L=!L:"=!"
set "B="
for %%d in ("!L!\native\native" "!L!\native" "!L!\bin" "!L!") do if not defined B if exist "%%~d\vise_core.dll" set "B=%%~d"
if not defined B (echo. & echo  ERROR: VISE ^(vise_core.dll^) was not found in "!L!". & echo  This mod needs the VISE mod loader. & goto fin)
if not exist "!B!\plugins\plein_essence" mkdir "!B!\plugins\plein_essence"
copy /y "files\plein_essence.asi" "!B!\plugins\" >nul || (echo. & echo  ERROR: cannot copy. Close the game and its launcher, then try again. & goto fin)
copy /y "files\plein_essence\*" "!B!\plugins\plein_essence\" >nul || (echo  ERROR: cannot copy. & goto fin)
if exist "!B!\plugins\plein_essence.ini" (copy /y "files\plein_essence.ini" "!B!\plugins\plein_essence.new.ini" >nul & echo  Your settings are kept. The new default file is plein_essence.new.ini.) else copy /y "files\plein_essence.ini" "!B!\plugins\" >nul
fc /b "files\plein_essence.asi" "!B!\plugins\plein_essence.asi" >nul || (echo  ERROR: the copy is not identical. & goto fin)
echo.
echo  Refuel mod installed in "!B!\plugins".
if "%~2"=="" (
 echo.
 echo  Optional: opening fuel flaps on 94 vehicles ^(see README.txt^).
 echo  Run Install-flaps.bat to add them.
)
:fin
echo.
if "%~2"=="" pause
