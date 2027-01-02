@echo off
rem Copyright (c) 2026-2027 ryudegel. All rights reserved.
rem SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 1
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto build
set "finder=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%finder%" goto missing
for /f "usebackq delims=" %%I in (`"%finder%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vcroot=%%I"
if not defined vcroot goto missing
call "%vcroot%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64
if errorlevel 1 goto missing
:build
if not exist build-msvc mkdir build-msvc
if not exist build-msvc goto failed
for %%T in (traditional_idl modern_xml) do (
  cl.exe /nologo /EHsc /utf-8 /std:c++17 /O2 /Ob2 /DNDEBUG /MD /Iinclude "examples\%%T.cpp" "lib\dds_xtypes.lib" /Fo"build-msvc\%%T.obj" /Fe"build-msvc\%%T.exe"
  if errorlevel 1 goto failed
)
copy /y "bin\dds_xtypes.dll" "build-msvc\dds_xtypes.dll" >nul || goto failed
build-msvc\traditional_idl.exe examples\Reading.idl || goto failed
build-msvc\modern_xml.exe examples\Reading.xml || goto failed
popd
exit /b 0
:missing
echo Visual Studio 2022 x64 C++ Build Tools are required. 1>&2
:failed
popd
exit /b 1
