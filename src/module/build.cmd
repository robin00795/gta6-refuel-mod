@echo off
rem "x64 Native Tools" prompt of Visual Studio; VISE_SDK = the "include" folder of the VISE SDK
cd /d "%~dp0"
if not defined VISE_SDK (echo Set VISE_SDK first & exit /b 1)
cl /nologo /std:c++20 /utf-8 /MT /DNOMINMAX /DWIN32_LEAN_AND_MEAN /O2 /EHa /LD /I "%VISE_SDK%" /Feplein_essence.asi module.cpp xaudio2.lib user32.lib hid.lib setupapi.lib
