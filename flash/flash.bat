@echo off
setlocal EnableExtensions EnableDelayedExpansion
chcp 65001 >nul

set "interactive=0"
if "%~1"=="" set "interactive=1"

set "flash_dir=%~dp0"
for %%i in ("%flash_dir%..") do set "repo_dir=%%~fi"
set "tools_dir=%flash_dir%tools"
set "cfg_file=%tools_dir%\arduino-cli.yaml"
set "cli=%tools_dir%\arduino-cli.exe"
set "lib_dir=%flash_dir%lib"
set "pairs_dir=%flash_dir%pairs"
set "common_dir=%repo_dir%\firmware\common"
set "arduino_dir=%LOCALAPPDATA%\remote-lighting"
set "data_dir=%arduino_dir%\data"
set "staging_dir=%arduino_dir%\staging"
set "user_dir=%arduino_dir%\user"
set "fqbn=esp8266:esp8266:d1_mini"
set "core_url=https://arduino.esp8266.com/stable/package_esp8266com_index.json"
if not defined index_url set "index_url=https://arduino-downloads.amperka.ru/p/packages/package_index.json"

set "sketch="
set "port="
set "pair_name=default"

:parse_args
if "%~1"=="" goto args_done
if /i "%~1"=="-sketch" goto arg_sketch
if /i "%~1"=="-port" goto arg_port
if /i "%~1"=="-pair" goto arg_pair
echo unknown argument: "%~1"
goto fail

:arg_sketch
set "sketch=%~2"
if not defined sketch goto fail_usage
shift
shift
goto parse_args

:arg_port
set "port=%~2"
if not defined port goto fail_usage
shift
shift
goto parse_args

:arg_pair
set "pair_name=%~2"
if not defined pair_name goto fail_usage
shift
shift
goto parse_args

:args_done
if not defined sketch goto ask_sketch
goto sketch_ready

:ask_sketch
echo what to flash?
echo   1) transmitter
echo   2) receiver
echo   3) test transmitter
echo   4) test receiver
set /p sketch_choice=select [1/2/3/4]: 
if "%sketch_choice%"=="1" set "sketch=transmitter"
if "%sketch_choice%"=="2" set "sketch=receiver"
if "%sketch_choice%"=="3" set "sketch=test_tx"
if "%sketch_choice%"=="4" set "sketch=test_rx"

:sketch_ready
if /i "%sketch%"=="transmitter" goto sketch_ok
if /i "%sketch%"=="receiver" goto sketch_ok
if /i "%sketch%"=="test_tx" goto sketch_ok
if /i "%sketch%"=="test_rx" goto sketch_ok
echo sketch must be transmitter, receiver, test_tx or test_rx
goto fail

:sketch_ok
powershell -NoProfile -Command "if ($env:pair_name -notmatch '^[A-Za-z0-9_-]{1,32}$') { exit 1 }"
if errorlevel 1 (
  echo invalid pair name
  goto fail
)

if defined port (
  powershell -NoProfile -Command "if ($env:port -notmatch '^((COM)?[0-9]{1,3})$') { exit 1 }"
  if errorlevel 1 (
    echo invalid port
    goto fail
  )
  echo %port%| findstr /r /x "[0-9][0-9]*" >nul
  if not errorlevel 1 set "port=COM%port%"
)

if not exist "%repo_dir%\firmware\transmitter" (
  echo missing transmitter sketch
  goto fail
)
if not exist "%repo_dir%\firmware\receiver" (
  echo missing receiver sketch
  goto fail
)
if not exist "%repo_dir%\firmware\test_tx" (
  echo missing test transmitter sketch
  goto fail
)
if not exist "%repo_dir%\firmware\test_rx" (
  echo missing test receiver sketch
  goto fail
)
if not exist "%common_dir%\pair_protocol.h" (
  echo missing pair_protocol.h
  goto fail
)
if not exist "%lib_dir%\rc_switch" (
  echo missing rc_switch library
  goto fail
)

if not exist "%pairs_dir%" mkdir "%pairs_dir%"
set "key_file=%pairs_dir%\%pair_name%.key"
set "pair_key="
if exist "%key_file%" set /p pair_key=<"%key_file%"
if defined pair_key goto key_ready
for /f "usebackq delims=" %%k in (`powershell -NoProfile -Command "$b=New-Object byte[] 8; [Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($b); [BitConverter]::ToString($b).Replace('-','')"`) do set "pair_key=%%k"
if not defined pair_key (
  echo key generation failed
  goto fail
)
> "%key_file%" echo !pair_key!
:key_ready
set "pair_key=%pair_key: =%"
powershell -NoProfile -Command "if ($env:pair_key -notmatch '^[0-9A-Fa-f]{16}$') { exit 1 }"
if errorlevel 1 (
  echo invalid key file
  goto fail
)

set "old_key="
if not exist "%common_dir%\pair_config.h" goto key_warned
for /f "tokens=3" %%k in ('findstr /c:"#define pair_key" "%common_dir%\pair_config.h"') do set "old_key=%%k"
if not defined old_key goto key_warned
set "old_key=%old_key:0x=%"
set "old_key=%old_key:ULL=%"
if /i "%old_key%"=="%pair_key%" goto key_warned
echo key changed: re-pair the receiver with SB2
:key_warned
call :write_config "%common_dir%\pair_config.h"
call :write_config "%repo_dir%\firmware\transmitter\pair_config.h"
call :write_config "%repo_dir%\firmware\receiver\pair_config.h"
call :write_config "%repo_dir%\firmware\test_tx\pair_config.h"
call :write_config "%repo_dir%\firmware\test_rx\pair_config.h"
copy /y "%common_dir%\pair_protocol.h" "%repo_dir%\firmware\transmitter\pair_protocol.h" >nul
copy /y "%common_dir%\pair_protocol.h" "%repo_dir%\firmware\receiver\pair_protocol.h" >nul
copy /y "%common_dir%\pair_protocol.h" "%repo_dir%\firmware\test_tx\pair_protocol.h" >nul
copy /y "%common_dir%\pair_protocol.h" "%repo_dir%\firmware\test_rx\pair_protocol.h" >nul

if exist "%cli%" goto cli_ready
for %%F in (arduino-cli.exe) do if not "%%~$PATH:F"=="" (
  if not exist "%tools_dir%" mkdir "%tools_dir%"
  set "cli=%%~$PATH:F"
  goto cli_ready
)
if not exist "%tools_dir%" mkdir "%tools_dir%"
echo downloading arduino-cli...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; Invoke-WebRequest -Uri 'https://github.com/arduino/arduino-cli/releases/download/v1.6.0/arduino-cli_1.6.0_Windows_64bit.zip' -OutFile '%tools_dir%\cli.zip'; Expand-Archive -Path '%tools_dir%\cli.zip' -DestinationPath '%tools_dir%' -Force; Remove-Item '%tools_dir%\cli.zip' -Force"
if errorlevel 1 goto fail
if not exist "%cli%" (
  for /r "%tools_dir%" %%f in (arduino-cli.exe) do if not exist "%cli%" copy /y "%%f" "%cli%" >nul
)
if not exist "%cli%" (
  echo arduino-cli download failed
  goto fail
)
:cli_ready

if not exist "%arduino_dir%" mkdir "%arduino_dir%"
if not exist "%data_dir%\packages" (
  if exist "%tools_dir%\data\packages" (
    echo moving arduino data...
    robocopy "%tools_dir%\data" "%data_dir%" /E /MOVE /NFL /NDL /NJH /NJS /NP >nul
  )
)
if not exist "%data_dir%" mkdir "%data_dir%"

> "%cfg_file%" echo directories:
>> "%cfg_file%" echo   data: '%data_dir%'
>> "%cfg_file%" echo   downloads: '%staging_dir%'
>> "%cfg_file%" echo   user: '%user_dir%'
>> "%cfg_file%" echo board_manager:
>> "%cfg_file%" echo   additional_urls:
>> "%cfg_file%" echo     - '%core_url%'

if exist "%data_dir%\packages\esp8266\hardware\esp8266\3.1.2\boards.txt" (
  "%cli%" --config-file "%cfg_file%" core list | findstr /b /c:"esp8266:esp8266 " >nul
  if not errorlevel 1 goto core_ready
)
if exist "%data_dir%\package_index.json" (
  findstr /c:"arduino-downloads.amperka.ru" "%data_dir%\package_index.json" >nul
  if errorlevel 1 del "%data_dir%\package_index.json"
)
if not exist "%data_dir%\package_index.json" (
  echo downloading package index...
  curl.exe -L -f -s -o "%data_dir%\package_index.json" "%index_url%"
  if errorlevel 1 (
    echo package index download failed
    goto fail
  )
)
if not exist "%data_dir%\library_index.json" (
  > "%data_dir%\library_index.json" echo {"libraries":[]}
)
if exist "%data_dir%\package_esp8266com_index.json" (
  findstr /c:"esp8266" "%data_dir%\package_esp8266com_index.json" >nul
  if errorlevel 1 del "%data_dir%\package_esp8266com_index.json"
)
if not exist "%data_dir%\package_esp8266com_index.json" (
  echo downloading esp8266 index...
  curl.exe -L -f -s -o "%data_dir%\package_esp8266com_index.json" "https://arduino.esp8266.com/stable/package_esp8266com_index.json"
  if errorlevel 1 (
    echo esp8266 index download failed
    goto fail
  )
)

echo checking esp8266 core...
"%cli%" --config-file "%cfg_file%" core install esp8266:esp8266
if errorlevel 1 goto fail

:core_ready
if defined port goto port_ready
set "ports_file=%TEMP%\flash_ports_%RANDOM%.txt"
"%cli%" --config-file "%cfg_file%" board list 2>nul | findstr /r /c:"^COM[0-9]" > "%ports_file%"
set "ports="
set "port_count=0"
for /f "usebackq tokens=1" %%p in ("%ports_file%") do (
  set "ports=!ports! %%p"
  set /a port_count+=1
)
del "%ports_file%" >nul 2>&1
if !port_count! equ 0 (
  echo no serial port found, pass -Port COMx
  goto fail
)
if !port_count! equ 1 (
  for %%p in (!ports!) do set "port=%%p"
  goto port_ready
)
set "port_index=0"
for %%p in (!ports!) do (
  set /a port_index+=1
  echo   !port_index!^) %%p
  set "port_!port_index!=%%p"
)
set /p port_choice=select port: 
powershell -NoProfile -Command "if ($env:port_choice -notmatch '^[0-9]{1,3}$') { exit 1 }"
if errorlevel 1 (
  echo invalid port choice
  goto fail
)
call set "port=%%port_!port_choice!%%"
if not defined port (
  echo invalid port choice
  goto fail
)
:port_ready
echo port: %port%
powershell -NoProfile -Command "if (-not ([System.IO.Ports.SerialPort]::GetPortNames() -contains $env:port)) { exit 1 }"
if errorlevel 1 (
  echo port not found: %port%
  goto fail
)

set "sketch_dir=%repo_dir%\firmware\%sketch%"
set "build_path=%arduino_dir%\build\%sketch%"
if not exist "%build_path%" mkdir "%build_path%"
echo flashing %sketch% to %port% (pair: %pair_name%)
"%cli%" --config-file "%cfg_file%" compile --fqbn "%fqbn%" --upload --port "%port%" --build-path "%build_path%" --libraries "%lib_dir%" "%sketch_dir%"
if errorlevel 1 goto fail
echo done: %sketch% uploaded to %port%
if "%interactive%"=="1" pause
exit /b 0

:write_config
> "%~1" echo #pragma once
>> "%~1" echo.
>> "%~1" echo #define pair_name "%pair_name%"
>> "%~1" echo #define pair_key 0x%pair_key%ULL
>> "%~1" echo.
exit /b

:fail_usage
echo missing argument value

:fail
echo.
echo flash failed
if "%interactive%"=="1" pause
exit /b 1

