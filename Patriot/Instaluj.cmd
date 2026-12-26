@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Patriot 6.3 - rEFInd
cd /d "%~dp0" || goto fail
if /I "%~1"=="admin" goto elevated
:menu
cls
echo ===========================================================
echo       PATRIOT 6.3     rEFInd     8BitDo Ultimate 2
echo ===========================================================
echo.
echo   6   Sprawdz wersje, Secure Boot i odbiornik USB
echo.
echo   Aktualizacja z Patriot 6.2
echo   P   Zrob kopie i przygotuj GNU63.efi do MokManager
echo       Zrestartuj komputer i zatwierdz hash. Zobacz Instrukcja.txt
echo   G   Aktywuj 6.3 po MOK. AUTO 4K, F6, lewy analog
echo   R   Przywroc 6.2
echo.
echo   1   Ustaw ponownie AUTO 4K, F6 i logi w aktywnym 6.3
echo   4   Wylacz stary zewnetrzny sterownik pada
echo   7   Czas menu startowego - 5, 10, 20, 30 lub 60 sekund
echo   8   Zbierz logi UEFI na pulpit
echo   9   Wlacz / wylacz dodatkowy log rEFInd
echo   0   Zakoncz
echo.
echo   Test w menu rEFInd 6.3 - F9, Enter, 4, K   DP i TV po 15 sekund
echo.
"%SystemRoot%\System32\choice.exe" /C 1234567890PGR /N /M "Wybierz [6 P G R 1 4 7 8 9 0]: "
set "N=%errorlevel%"
if "%N%"=="10" exit /b 0
if %N% GTR 13 goto fail
if %N% LSS 1 goto fail
for %%I in (2 3 5) do if "%N%"=="%%I" goto menu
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
