@rem SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
@rem SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
@rem See LICENSE for personal study rights and restrictions on use and distribution.
@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
echo DDS XTypes R0.29b-2 MSVC fix - Windows x64 verification
if not exist "CMakeLists.txt" goto badsource
if not exist "tools\verification\RunVerification.cmake" goto badsource
echo 1. Visual Studio 2022
echo 2. Visual Studio 2019
choice /c 12 /n /m "Select Visual Studio [1/2]: "
if errorlevel 255 goto missing
if errorlevel 2 goto vs2019
if not errorlevel 1 exit /b 1
set "GEN=Visual Studio 17 2022"
set "VRANGE=[17.0,18.0)"
goto locate
:vs2019
set "GEN=Visual Studio 16 2019"
set "VRANGE=[16.0,17.0)"
:locate
set "CMAKE=cmake.exe"
where cmake.exe >nul 2>&1
if not errorlevel 1 goto run
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
set "VSROOT="
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -version "%VRANGE%" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT goto missing
set "CMAKE=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not exist "%CMAKE%" goto missing
:run
set "RUN=%CD%\verification\run-%RANDOM%-%RANDOM%"
"%CMAKE%" "-DVERIFY_GENERATOR=%GEN%" -DVERIFY_ARCH=x64 "-DVERIFY_OUT=%RUN%" -P "%CD%\tools\verification\RunVerification.cmake"
set "RC=%ERRORLEVEL%"
if exist "%RUN%\report.html" start "" "%RUN%\report.html"
echo.
echo Result directory: "%RUN%"
echo Exit code: %RC%
pause
exit /b %RC%
:badsource
echo Extract the runner ZIP into the source ZIP root containing CMakeLists.txt.
pause
exit /b 1
:missing
echo Install CMake 3.21+ and Visual Studio C++ Desktop workload with Windows SDK.
pause
exit /b 1
