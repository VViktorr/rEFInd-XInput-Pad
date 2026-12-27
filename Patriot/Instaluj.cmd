@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Patriot 6.4 - rEFInd
cd /d "%~dp0" || goto fail
if /I "%~1"=="admin" goto elevated
:menu
cls
echo ===========================================================
echo       PATRIOT 6.4     rEFInd     8BitDo Ultimate 2
echo ===========================================================
echo.
echo   6   Sprawdz wersje, Secure Boot i odbiornik USB
echo.
echo   Aktualizacja z Patriot 6.2 lub 6.3 - eksperymentalna proba wspolnego GOP
echo   K   Wykonaj osobna kopie aktywnego loadera i refind.conf
echo   U   Skopiuj GNU63.efi (tylko gdy aktywne jest 6.2)
echo   V   Aktywuj 6.3 po zatwierdzeniu Patriot63\GNU63.efi w MOK
echo   P   Skopiuj GNU64.efi do Patriot64 (tylko gdy aktywne jest 6.3)
echo   G   Aktywuj Patriot 6.4 po zatwierdzeniu Patriot64\GNU64.efi w MOK
echo   B   Przywroc Patriot 6.3
echo   R   Przywroc Patriot 6.2
echo.
echo   1   Ustaw ponownie AUTO 4K, F6 i logi w aktywnym 6.4
echo   4   Wylacz stary zewnetrzny sterownik pada
echo   7   Czas menu startowego - 5, 10, 20, 30 lub 60 sekund
echo   8   Zbierz logi UEFI na pulpit
echo   9   Wlacz / wylacz dodatkowy log rEFInd
echo   0   Zakoncz
echo.
echo   Test 6.4: F9, Enter, F12, K - proba wspolnego GOP. Zachowano F8/F11.
echo.
"%SystemRoot%\System32\choice.exe" /C 1234567890KUVPGBR /N /M "Wybierz [6 K U V P G B R 1 4 7 8 9 0]: "
set "N=%errorlevel%"
if "%N%"=="10" exit /b 0
if %N% GTR 17 goto fail
if %N% LSS 1 goto fail
for %%I in (2 3 5) do if "%N%"=="%%I" goto menu
if "%N%"=="11" set "N=18"
if "%N%"=="12" set "N=11"
if "%N%"=="13" set "N=12"
if "%N%"=="14" set "N=14"
if "%N%"=="15" set "N=15"
if "%N%"=="16" set "N=16"
if "%N%"=="17" set "N=17"
if not exist "Patriot.ps1" goto missing
echo Otwieram okno administratora. Potwierdz monit Windows.
set "PATFILE=%~f0"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -Command "try {Start-Process -FilePath $env:PATFILE -Verb RunAs -ArgumentList 'admin %N%' -Wait -ErrorAction Stop} catch {Write-Host $_.Exception.Message; exit 1}"
if errorlevel 1 goto fail
goto menu
:elevated
if not exist "Patriot.ps1" goto missing
set "PATNUM=%~2"
echo Wybrano opcje %PATNUM%. Trwa sprawdzanie...
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy RemoteSigned -Command "try {$ErrorActionPreference='Stop'; $p=Join-Path (Get-Location).Path 'Patriot.ps1'; if ((Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash -ne 'b263b789ad041e562d0580069f6367d649ef83ce7cc59fb4df842812360d61b3'){throw 'Zmieniony plik Patriot.ps1. Wypakuj ponownie.'}; Unblock-File -LiteralPath $p; & $p -Action $env:PATNUM} catch {Write-Host 'BLAD:' $_.Exception.Message -ForegroundColor Red; Write-Host $_.InvocationInfo.PositionMessage; exit 1}"
if errorlevel 1 goto fail
echo Koniec operacji.
pause
exit /b 0
:missing
echo Brak Patriot.ps1. Rozpakuj caly ZIP do jednego folderu.
:fail
echo Nie ukonczono operacji. Zrob zdjecie komunikatu powyzej.
pause
exit /b 1
